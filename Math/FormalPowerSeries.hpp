#ifndef FormalPowerSeries_HPP
#define FormalPowerSeries_HPP

#include "SparseFPSExp.hpp"
#include "convolution.hpp"
#include <algorithm>
#include <array>
#include <cassert>
#include <cstdint>
#include <memory>
#include <optional>
#include <type_traits>
#include <utility>
#include <vector>

namespace fps_detail {

// Newton 法の各段で必要な積の一部分だけを返す。作業領域は呼び出し中に使い回す。
template<class M>
class Products {
    using V = std::vector<M>;
    using U = std::uint32_t;
    static constexpr U mod = convolution_detail::FixedMod<M>::value;
    static constexpr U cap = convolution_detail::capacity<mod>;
    using Ntt = convolution_detail::Ntt<cap ? mod : 998244353>;
    std::unique_ptr<U[]> buf;
    int capacity = 0;
    U* x = nullptr;
    U* y = nullptr;
    U* tmp = nullptr;

    void reserve(int z, int lanes = 2) {
        if (capacity >= z && (lanes == 2 || tmp)) return;
        const int pitch = z + (z >= 4096 ? 384 : 16);
        const std::size_t words = std::size_t(pitch) * lanes;
        std::size_t alignment = 64;
#if defined(__linux__) && defined(MADV_HUGEPAGE) && !defined(CONVOLUTION_PORTABLE)
        if (z >= (1 << 18)) alignment = 1u << 21;
#endif
        buf.reset(new U[words + alignment / sizeof(U) - 1]);
        x = buf.get() + ((-reinterpret_cast<std::uintptr_t>(buf.get()) & (alignment - 1)) / sizeof(U));
        y = x + pitch;
        tmp = lanes == 3 ? y + pitch : nullptr;
        capacity = z;
#if defined(__linux__) && defined(MADV_HUGEPAGE) && !defined(CONVOLUTION_PORTABLE)
        if (alignment > 64) ::madvise(x, words * sizeof(U) / alignment * alignment, MADV_HUGEPAGE);
#endif
    }

    static void load(U* dst, const V& src, int n) {
        int size = std::min(n, int(src.size()));
        for (int i = 0; i < size; ++i) dst[i] = src[i].val();
        std::fill(dst + size, dst + n, 0u);
    }
    static bool fast(int m, int k) {
        if constexpr (cap) return unsigned(m) <= cap / 2 && k > m / 2 && Ntt::can_fuse(2 * m);
        return false;
    }

    // 自前の固定法 ModInt なら連続した係数を NTT の初段で直接読める。
    static constexpr bool direct = modular::detail::native<M> && mod &&
        sizeof(M) == sizeof(U) && std::is_trivially_copyable_v<M>;
    using Source = std::conditional_t<direct, M, U>;
    static const Source* input(U* dst, const V& src, int n, bool partial = false) {
        if constexpr (direct) {
            if (int(src.size()) >= (partial ? n - n / 4 : n)) return src.data();
        }
        load(dst, src, n);
        return nullptr;
    }

    // y に残る g の正変換を補正の 2 回の積で共用する。
    template<bool Ready>
    void correct(const V& f, V& g, int m, int k) {
        const Source* left = input(x, f, 2 * m, true);
        const Source* right = Ready ? nullptr : input(y, g, m);
        Ntt::template fused<Ready, true, false, Source, true>(x, y, 2 * m, std::min(2 * m, int(f.size())), m, left, right);
        std::fill(x + k, x + m, 0u);
        Ntt::template fused<true, false, true, U, true>(x, y, 2 * m, m, m);
        g.resize(m + k);
        for (int i = 0; i < k; ++i) g[m + i] = M::raw(x[i]);
    }

    template<U P>
    V range(const V& a, int na, const V& b, int nb, int start, int count) {
        if (!na || !nb) return V(count);
        // x^z - 1 で折り返す部分が [0,start) に収まればよい。
        if constexpr (convolution_detail::capacity<P>) {
            const auto need = std::max<long long>({na, nb, start + count, 1LL * na + nb - 1 - start});
            using Ntt = convolution_detail::Ntt<P>;
            if (need <= convolution_detail::capacity<P> && std::min({na, nb, count}) > 24) {
                int z = 1;
                while (z < need) z *= 2;
                reserve(z);
                const bool square = &a == &b && na == nb;
                U* rhs = square ? x : y;
                const bool fuse = Ntt::can_fuse(z);
                auto load = [&](U* dst, const V& src, int size) {
                    for (int i = 0; i < size; ++i) dst[i] = src[i].val();
                    const int pad = fuse && size <= z / 2 ? z / 2 : z;
                    std::fill(dst + size, dst + pad, 0);
                };
                load(x, a, na);
                if (!square) load(rhs, b, nb);
                if (fuse) {
                    Ntt::fused(x, rhs, z, na, nb);
                } else {
                    Ntt::transform(x, z);
                    if (!square) Ntt::transform(rhs, z);
                    for (int i = 0; i < z; ++i) x[i] = std::uint64_t(x[i]) * rhs[i] % P;
                    Ntt::template transform<true>(x, z);
                    const U scale = P - (P - 1) / z;
                    for (int i = start; i < start + count; ++i)
                        x[i] = std::uint64_t(x[i]) * scale % P;
                }
                V out(count);
                for (int i = 0; i < count; ++i) out[i] = M::raw(x[start + i]);
                return out;
            }
        }
        if (std::min({na, nb, count}) <= 24) {
            V c(count);
            for (int i = std::max(0, start - nb + 1); i < na; ++i)
                for (int j = std::max(0, start - i); j < std::min(nb, start + count - i); ++j)
                    c[i + j - start] += a[i] * b[j];
            return c;
        }
        V u, v;
        const V* x = &a;
        const V* y = &b;
        if (na < int(a.size())) u.assign(a.begin(), a.begin() + na), x = &u;
        if (&a == &b && na == nb) y = x;
        else if (nb < int(b.size())) v.assign(b.begin(), b.begin() + nb), y = &v;
        auto c = ::convolution(*x, *y);
        c.resize(start + count);
        if (start) c.erase(c.begin(), c.begin() + start);
        return c;
    }

public:
    static bool can_split(int m, int k) { return fast(m, k); }
    void prepare(int n, int lanes = 2) {
        if constexpr (cap) {
            if (n >= 4096 && unsigned(n) <= cap && Ntt::can_fuse(n)) {
                int z = 1;
                while (z < n) z *= 2;
                reserve(z, lanes);
            }
        }
    }

    // b*q の m-1 次以降は a と一致する。巡回積の折り返し分も a から引き戻せる。
    bool remainder(const V& a, const V& b, const V& q, V& r, int m) {
        if constexpr (!cap) return false;
        int k = int(q.size());
        if (std::max(m, k) > int(cap)) return false;
        int z = 1;
        while (z < std::max(m, k)) z *= 2;
        if (m <= z / 2 + 1 || k <= z / 16 || k + m - 2 <= z || !Ntt::can_fuse(z)) return false;
        reserve(z);
        load(x, q, k <= z / 2 ? z / 2 : z);
        load(y, b, z);
        Ntt::fused(x, y, z, k, m);
        r.resize(m - 1);
        for (int i = 0; i < m - 1; ++i) r[i] = a[i] - M::raw(x[i]);
        for (int i = 0; i < k + m - 1 - z; ++i) r[i] += a[i + z];
        return true;
    }

    // 逆順にした係数を幅 w で割る。除数とその逆数は最初の 1 回だけ正変換する。
    void divide_blocks(const V& a, const V& b, const V& h, V& q, V& r, int k, int w) {
        const int d = int(b.size()) - 1;
        reserve(2 * w, 3);
        q.resize(k);
        r.assign(a.begin(), a.begin() + d);
        load(y, h, w);
        load(tmp, b, w);
        for (int s = 0; s < k;) {
            const int len = std::min(w, k - s);
            // 前の積の上半分のうち、商の末尾を越えた部分は余りに回す。
            if (s && len < d)
                for (int j = len; j < d; ++j) r[d - 1 - j + len] -= M::raw(x[j]);
            for (int i = 0; i < len; ++i) {
                M v = a[k + d - 1 - s - i];
                if (s && i < d) v -= M::raw(x[i]);
                x[i] = v.val();
            }
            std::fill(x + len, x + w, 0u);
            if (s) Ntt::template fused<true, false, true>(x, y, 2 * w, w, w);
            else Ntt::template fused<false, false, true>(x, y, 2 * w, w, w);
            for (int i = 0; i < len; ++i) q[k - 1 - s - i] = M::raw(x[i]);
            // 最後のブロックの端も w に合わせて、余りへの寄与を上半分に置く。
            if (len < w) {
                std::move_backward(x, x + len, x + w);
                std::fill(x, x + w - len, 0u);
            }
            if (s) Ntt::template fused<true, true>(x, tmp, 2 * w, w, w);
            else Ntt::template fused<false, true>(x, tmp, 2 * w, w, w);
            s += len;
        }
        for (int i = 0; i < d; ++i) r[d - 1 - i] -= M::raw(x[i]);
    }

    // 商の前半と後半で分母の逆数 h の変換を共用する。
    // log と pow では分子が Da = x*a'。係数を使う位置で作り、微分の配列を省く。
    enum class Mode { Divide, Log, Power };
    template<Mode mode = Mode::Divide>
    bool quotient(const V& a, const V& b, const V& h, V& q, int m, int k, M scale = M(1)) {
        if (!fast(m, k)) return false;
        reserve(2 * m, 3);
        auto numerator = [&](int i) {
            if constexpr (mode != Mode::Divide) return a[i] * M::raw(i);
            else return a[i];
        };
        const Source* left = nullptr;
        if constexpr (mode != Mode::Divide) {
            const int len = std::min(m, int(a.size()));
            for (int i = 0; i < len; ++i) x[i] = numerator(i).val();
            std::fill(x + len, x + m, 0u);
        } else left = input(x, a, m);
        Ntt::template fused<false, false, true, Source>(x, y, 2 * m, m, m, left, input(y, h, m));
        // log は逆数表に、pow は定数倍した結果を直接書き出す。
        auto write = [&](int start, int len) {
            for (int i = 0; i < len; ++i) {
                M v = M::raw(x[i]);
                if constexpr (mode == Mode::Log) v *= q[start + i];
                if constexpr (mode == Mode::Power) v *= scale;
                q[start + i] = v;
            }
        };
        if constexpr (mode == Mode::Log) q = inverse_table<M>(m + k - 1);
        else q.resize(m + k);
        write(0, m);
        Ntt::template fused<false, true, false, Source>(x, tmp, 2 * m, m, std::min(2 * m, int(b.size())),
                                                      nullptr, input(tmp, b, 2 * m, true));
        const int len = std::clamp(int(a.size()) - m, 0, k);
        for (int i = 0; i < len; ++i) x[i] = (numerator(m + i) - M::raw(x[i])).val();
        for (int i = len; i < k; ++i) x[i] = (-M::raw(x[i])).val();
        std::fill(x + k, x + m, 0u);
        Ntt::template fused<true, false, true>(x, y, 2 * m, m, m);
        write(m, k);
        return true;
    }

    // g の確定した m 項とその逆数 h の変換を、同じ段の各補正で再利用する。
    // 平方根では g^2 の下位 m 項が既知なので、長さ m の巡回平方から上位を復元できる。
    template<bool Root, bool Derive = false>
    bool step(const V& a, V& g, V& h, int k, int next, const M* iv = nullptr, int m = 0) {
        if (!m) m = int(g.size());
        if (m < 128 || !fast(m, k) || int(h.size()) < k) return false;
        reserve(2 * m, Root ? 2 : 3);
        if constexpr (Root) {
            Ntt::template fused<false, false, false, Source>(x, x, m, m, m, input(x, g, m));
            const M half = M::raw((mod + 1) / 2);
            for (int i = 0; i < k; ++i) {
                M s = i < int(a.size()) ? a[i] : M(0);
                if (i + m < int(a.size())) s += a[m + i];
                x[i] = ((s - M::raw(x[i])) * half).val();
            }
        } else {
            // d = d0 + x^m d1 と分ける。d0*g の下半分は Dg なので、
            // 巡回積からそれを引けば上半分だけが残る。d1*g*h は d1 に戻る。
            const Source* left = nullptr;
            if constexpr (Derive) {
                const int len = std::min(m, int(a.size()));
                for (int i = 0; i < len; ++i) x[i] = (M::raw(i) * a[i]).val();
                std::fill(x + len, x + m, 0u);
            } else left = input(x, a, m);
            Ntt::template fused<false, false, false, Source>(x, tmp, m, m, m, left, input(tmp, g, m));
            for (int i = 0; i < k; ++i) x[i] = (M::raw(x[i]) - M::raw(i) * g[i]).val();
        }
        std::fill(x + k, x + m, 0u);
        Ntt::template fused<false, false, true, Source>(x, y, 2 * m, m, m, nullptr, input(y, h, m));
        if constexpr (!Root) {
            for (int i = 0; i < k; ++i) {
                M e = M::raw(x[i]);
                if constexpr (Derive) {
                    // 上半分では (m+i) による微分と積分が打ち消し合う。
                    e *= iv[m + i];
                    if (m + i < int(a.size())) e += a[m + i];
                } else {
                    if (m + i < int(a.size())) e += a[m + i];
                    e *= iv[m + i];
                }
                x[i] = e.val();
            }
            std::fill(x + k, x + m, 0u);
            if (next > m / 2) {
                h.resize(m + next);
                for (int i = 0; i < next; ++i) h[m + i] = M::raw(x[i]);
            }
            Ntt::doubled_low(x, tmp, m, input(tmp + m, g, m));
        }
        if (int(g.size()) < m + k) g.resize(m + k);
        for (int i = 0; i < k; ++i) g[m + i] = M::raw(x[i]);
        if (next > m / 2) {
            if constexpr (Root) correct<true>(g, h, m, next);
            else {
                // 更新前に gh = 1 + x^m U。g を g(1 + x^m E) に延ばすとき
                // h の追記分は -h(U + E)。巡回積 1 + U は残った変換だけで作れる。
                Ntt::cached_cyclic(tmp, y, m);
                for (int i = 0; i < next; ++i) tmp[i] = (M::raw(tmp[i]) + h[m + i]).val();
                tmp[0] = (M::raw(tmp[0]) - M(1)).val();
                std::fill(tmp + next, tmp + m, 0u);
                Ntt::template fused<true, false, true>(tmp, y, 2 * m, m, m);
                for (int i = 0; i < next; ++i) h[m + i] = -M::raw(tmp[i]);
            }
        } else if (next > 0) extend_inverse(g, h, next);
        return true;
    }

    V part(const V& a, const V& b, int count, int start = 0) {
        const int na = std::min(int(a.size()), start + count);
        const int nb = std::min(int(b.size()), start + count);
        constexpr U p = convolution_detail::FixedMod<M>::value;
        if constexpr (!p) {
            if (M::mod() == 998244353) return range<998244353>(a, na, b, nb, start, count);
        }
        return range<p>(a, na, b, nb, start, count);
    }

    // f*g = 1 mod x^m。上半分の誤差に -g を掛け、既知の係数はそのままにする。
    void extend_inverse(const V& f, V& g, int k) {
        const int m = int(g.size());
        if (fast(m, k)) {
            reserve(2 * m);
            correct<false>(f, g, m, k);
            return;
        }
        auto delta = part(f, g, k, m);
        delta = part(delta, g, k);
        for (M x : delta) g.push_back(-x);
    }
};

// 奇素数体での Tonelli-Shanks。2 根のうち代表元の小さい方を返す。
template<class M>
std::optional<M> constant_root(M a) {
    if (a == M(1)) return a;
    const int p = M::mod();
    if (a.pow((p - 1) / 2) != M(1)) return std::nullopt;
    int q = p - 1, s = 0;
    while (!(q & 1)) q >>= 1, ++s;
    M r = a.pow((q + 1) / 2), t = a.pow(q);
    if (t != M(1)) {
        M c = M(convolution_detail::generator(p)).pow(q);
        while (t != M(1)) {
            int i = 1;
            for (M u = t * t; u != M(1); u *= u) ++i;
            M b = c;
            for (int j = i + 1; j < s; ++j) b *= b;
            r *= b;
            c = b * b;
            t *= c;
            s = i;
        }
    }
    return r.val() <= (-r).val() ? r : -r;
}

} // namespace fps_detail

// a[i] は x^i の係数。精度 n を指定する演算では足りない項を 0 とみなす。
template<class Mint = ModInt998244353>
class FormalPowerSeries : public std::vector<Mint> {
    using Base = std::vector<Mint>;
    using F = FormalPowerSeries;
    using M = Mint;
    using Terms = std::vector<std::pair<int, M>>;
    using Products = fps_detail::Products<M>;
    int len() const { return int(this->size()); }

    // 密な入力は先頭の少数項を見た時点で打ち切る。
    bool sparse(int n, int limit, Terms& terms) const {
        for (int i = 1; i < std::min(n, len()); ++i) {
            if ((*this)[i] == M(0)) continue;
            if (int(terms.size()) == limit) return false;
            terms.emplace_back(i, (*this)[i]);
        }
        return true;
    }

    static F solve_sparse(const F& a, const Terms& terms, M inv0, int n) {
        F g(n);
        if (terms.empty()) {
            for (int i = 0; i < std::min(n, a.len()); ++i) g[i] = a[i] * inv0;
            return g;
        }
        int active = 0;
        for (int i = 0; i < n; ++i) {
            while (active < int(terms.size()) && terms[active].first <= i) ++active;
            M s = sparse_fps_detail::dot(g.data() + i, terms.data(), active);
            g[i] = (a.coeff(i) - s) * inv0;
        }
        return g;
    }

    F inverse(int n, Products& work) const {
        M inv0 = (*this)[0].inv();
        Terms terms;
        if (sparse(n, 32, terms)) return solve_sparse(F{1}, terms, inv0, n);
        work.prepare(n);
        F g{inv0};
        g.reserve(n);
        while (g.len() < n) work.extend_inverse(*this, g, std::min(g.len(), n - g.len()));
        return g;
    }

    // f*y' = k*f'*y。疎な f の非零項だけで冪の係数を決める。
    static F sparse_power(const Terms& terms, M a0, M y0, M k, int n) {
        F y(n);
        y[0] = y0;
        if (terms.empty()) return y;
        const auto iv = inverse_table<M>(n - 1);
        const M scale = a0.inv();
        const M exponent = k + 1;
        for (int i = 1; i < n; ++i) {
            M s = 0;
            for (auto [j, c] : terms) {
                if (j > i) break;
                s += (exponent * M::raw(j) - M::raw(i)) * c * y[i - j];
            }
            y[i] = s * scale * iv[i];
        }
        return y;
    }

    // 形式的な除算。分母の逆数を前半だけ計算し、残差から商の後半を補う。
    F divide(const F& b, int n, Products& work) const {
        assert(n >= 0);
        if (!n) return {};
        assert(b.coeff(0) != M(0));
        Terms terms;
        if (b.sparse(n, 32, terms)) return solve_sparse(*this, terms, b[0].inv(), n);
        int m = 1;
        while (m < n - m) m *= 2;
        work.prepare(n, 3);
        F h = b.inverse(m, work), q;
        if (work.quotient(*this, b, h, q, m, n - m)) return q;
        q = work.part(*this, h, m);
        auto r = work.part(b, q, n - m, m);
        for (int i = m; i < n; ++i) r[i - m] = coeff(i) - r[i - m];
        auto t = work.part(r, h, n - m);
        q.insert(q.end(), t.begin(), t.end());
        return q;
    }

    // log f または scale * D(log f) を求める。
    template<typename Products::Mode mode>
    bool dense_log(F& q, int n, Products& work, M scale) const {
        int m = 1;
        while (m < n - m) m *= 2;
        if (!work.can_split(m, n - m)) return false;
        work.prepare(n, 3);
        F h = inverse(m, work);
        return work.template quotient<mode>(*this, *this, h, q, m, n - m, scale);
    }

    // 補正で使い終わった逆数表の部分に、確定した係数を順に書き込む。
    // Derive のときは入力を微分しながら読み、微分済みの列を別に作らない。
    template<bool Derive>
    static F solve_packed(const F& a, M c, int n, Products& work) {
        if (n < 1024) return {};
        int half = 1;
        while (half < n - half) half *= 2;
        if (!work.can_split(half, n - half)) return {};
        work.prepare(n, 3);
        F g = inverse_table<M>(n - 1);
        g[0] = c;
        for (int i = 1; i < 128; ++i) {
            M s = 0;
            for (int j = 1; j <= i && j < a.len(); ++j) {
                M v = a[j];
                if constexpr (Derive) v *= M::raw(j);
                s += v * g[i - j];
            }
            g[i] *= s;
        }
        F h = g.inverse(128, work);
        h.reserve(n / 2);
        for (int m = 128; m < n; m *= 2) {
            const int k = std::min(m, n - m);
            const int next = std::min(m, n - m - k - m);
            const bool ok = work.template step<false, Derive>(a, g, h, k, next, g.data(), m);
            assert(ok);
            (void)ok;
        }
        return g;
    }

    // D = x d/dx として、Dg = d*g, g[0] = c を解く。
    // pow では d を直接作り、log の積分と exp の微分を相殺する。
    static F solve_dense(const F& d, M c, int n, Products& work) {
        F g{c}, h{c.inv()};
        g.reserve(n);
        h.reserve(n / 2);
        const auto iv = inverse_table<M>(n - 1);
        work.prepare(n, 3);
        while (g.len() < n) {
            const int m = g.len(), k = std::min(m, n - m);
            const int next = std::min(m, n - m - k - m);
            if (work.template step<false>(d, g, h, k, next, iv.data())) continue;
            // h = 1/g mod x^m。
            // D(f - log g) = (g*Df - Dg)*h。分子の下位 m 項は 0。
            auto e = work.part(d, g, k, m);
            e = work.part(e, h, k);
            for (int i = 0; i < k; ++i) e[i] *= iv[m + i];
            auto t = work.part(g, e, k);
            g.insert(g.end(), t.begin(), t.end());
            if (next > 0) work.extend_inverse(g, h, next);
        }
        return g;
    }

    // 各区間で階乗の部分積を独立に計算し、区間の境界だけで倍率を伝播させる。
    F shift_dense(M c) const {
        constexpr auto mod = convolution_detail::FixedMod<M>::value;
        constexpr int lanes = 8;
        const int n = len(), w = (n - 1) / lanes;
        ConvolutionWorkspace<mod> work(n, n);
        auto a = work.a().data(), b = work.b().data();
        F inv(n);
        M f[lanes], q[lanes], p[lanes];
        for (M& x : f) x = 1;
        for (int i = 1; i <= w; ++i) {
            for (int j = 0; j < lanes; ++j) {
                int k = j * w + i;
                f[j] *= M::raw(k);
                a[n - 1 - k] = ((*this)[k] * f[j]).val();
            }
        }
        a[n - 1] = (*this)[0].val();
        M fact = f[0];
        for (int j = 1; j < lanes; ++j) {
            for (int i = n - 1 - (j + 1) * w; i < n - 1 - j * w; ++i)
                a[i] = (M::raw(a[i]) * fact).val();
            fact *= f[j];
        }
        for (int i = lanes * w + 1; i < n; ++i) {
            fact *= M::raw(i);
            a[n - 1 - i] = ((*this)[i] * fact).val();
        }
        M cur = fact.inv();
        for (int i = n - 1; i > lanes * w; --i) {
            inv[i] = cur;
            cur *= M::raw(i);
        }
        for (int j = lanes - 1; j >= 0; --j) {
            q[j] = cur;
            cur *= f[j];
        }
        inv[0] = 1;
        for (int i = w; i; --i) {
            for (int j = 0; j < lanes; ++j) {
                int k = j * w + i;
                inv[k] = q[j];
                q[j] *= M::raw(k);
            }
        }
        p[0] = 1;
        for (int j = 1; j < lanes; ++j) p[j] = p[j - 1] * c;
        M step = p[lanes - 1] * c;
        for (int i = 0; i < lanes * w; i += lanes) {
            for (int j = 0; j < lanes; ++j) {
                b[i + j] = (p[j] * inv[i + j]).val();
                p[j] *= step;
            }
        }
        for (int i = lanes * w; i < n; ++i) b[i] = (p[i - lanes * w] * inv[i]).val();
        using Ntt = convolution_detail::Ntt<mod>;
        int z = 1;
        while (z < 2 * n - 1) z *= 2;
        const long long extra = 2 * n - 1 - z / 2;
        if (extra * extra > z && Ntt::can_fuse(z)) {
            std::fill(a + n, a + z / 2, 0u);
            std::fill(b + n, b + z / 2, 0u);
            Ntt::template fused<false, false, true>(a, b, z, n, n);
        } else work.multiply_reduced();
        for (int i = 0; i < n; ++i) inv[i] *= M::raw(a[n - 1 - i]);
        return inv;
    }

public:
    using Base::Base;
    using Base::operator=;
    FormalPowerSeries() = default;
    FormalPowerSeries(const Base& a) : Base(a) {}
    FormalPowerSeries(Base&& a) : Base(std::move(a)) {}

    M coeff(int i) const { return 0 <= i && i < len() ? (*this)[i] : M(0); }
    void shrink() {
        while (!this->empty() && this->back() == M(0)) this->pop_back();
    }
    F pre(int n) const {
        assert(n >= 0);
        F a(n);
        std::copy_n(this->begin(), std::min(n, len()), a.begin());
        return a;
    }
    F rev() const { return F(this->rbegin(), this->rend()); }
    M eval(M x) const {
        M y = 0;
        for (auto it = this->rbegin(); it != this->rend(); ++it) y = y * x + *it;
        return y;
    }

    F& operator+=(const F& b) {
        if (len() < b.len()) this->resize(b.size());
        for (int i = 0; i < b.len(); ++i) (*this)[i] += b[i];
        return *this;
    }
    F& operator-=(const F& b) {
        if (len() < b.len()) this->resize(b.size());
        for (int i = 0; i < b.len(); ++i) (*this)[i] -= b[i];
        return *this;
    }
    F& operator+=(M c) {
        if (this->empty()) this->push_back(c);
        else (*this)[0] += c;
        return *this;
    }
    F& operator-=(M c) { return *this += -c; }
    F& operator*=(M c) {
        for (M& x : *this) x *= c;
        return *this;
    }
    F& operator/=(M c) { return *this *= c.inv(); }
    F& operator*=(const F& b) { return *this = *this * b; }
    F& operator/=(const F& b) { return *this = *this / b; }
    F& operator%=(const F& b) { return *this = *this % b; }
    F& operator<<=(int k) {
        assert(k >= 0);
        this->insert(this->begin(), k, M(0));
        return *this;
    }
    F& operator>>=(int k) {
        assert(k >= 0);
        this->erase(this->begin(), this->begin() + std::min(k, len()));
        return *this;
    }
    F operator-() const {
        F a = *this;
        for (M& x : a) x = -x;
        return a;
    }
    friend F operator+(F a, const F& b) { a += b; return a; }
    friend F operator-(F a, const F& b) { a -= b; return a; }
    friend F operator+(F a, M c) { a += c; return a; }
    friend F operator+(M c, F a) { a += c; return a; }
    friend F operator-(F a, M c) { a -= c; return a; }
    friend F operator-(M c, const F& a) { return -a + c; }
    friend F operator*(F a, M c) { a *= c; return a; }
    friend F operator*(M c, F a) { a *= c; return a; }
    friend F operator/(F a, M c) { a /= c; return a; }
    friend F operator*(const F& a, const F& b) {
        // 多数の小さな多項式を掛ける際は一時配列の確保を省く。
        constexpr auto p = convolution_detail::FixedMod<M>::value;
        if constexpr (p && p <= (1u << 30)) {
            if (a.size() + b.size() <= 32 && !a.empty() && !b.empty()) {
                std::uint64_t t[31]{};
                for (int i = 0; i < a.len(); ++i)
                    for (int j = 0; j < b.len(); ++j)
                        t[i + j] += std::uint64_t(a[i].val()) * b[j].val();
                F c(a.size() + b.size() - 1);
                for (int i = 0; i < c.len(); ++i) c[i] = M::raw(int(t[i] % p));
                return c;
            }
        }
        return ::convolution<M>(a, b);
    }
    friend F operator<<(F a, int k) { a <<= k; return a; }
    friend F operator>>(F a, int k) { a >>= k; return a; }

    F mul_trunc(const F& b, int n) const {
        assert(n >= 0);
        return Products{}.part(*this, b, n);
    }
    F diff() const {
        F a(std::max(0, len() - 1));
        for (int i = 1; i < len(); ++i) a[i - 1] = (*this)[i] * M(i);
        return a;
    }
    F integral() const {
        F a = inverse_table<M>(len());
        for (int i = 0; i < len(); ++i) a[i + 1] *= (*this)[i];
        return a;
    }

    F inv(int n) const {
        assert(n >= 0);
        if (!n) return {};
        assert(coeff(0) != M(0));
        Products work;
        return inverse(n, work);
    }
    F inv() const { return inv(len()); }

    // 形式的な除算。
    F div(const F& b, int n) const {
        Products work;
        return divide(b, n, work);
    }
    F div(const F& b) const { return div(b, len()); }

    F log(int n) const {
        assert(0 <= n && n <= M::mod());
        if (!n) return {};
        assert(coeff(0) == M(1));
        Terms terms;
        if (n >= 128 && !sparse(n, 32, terms)) {
            Products work;
            F q;
            if (dense_log<Products::Mode::Log>(q, n, work, M(1))) return q;
        }
        F d(std::min(n, len()) - 1);
        for (int i = 1; i <= d.len(); ++i) d[i - 1] = (*this)[i] * M::raw(i);
        return d.div(*this, n - 1).integral();
    }
    F log() const { return log(len()); }

    F exp(int n) const {
        assert(0 <= n && n <= M::mod());
        if (!n) return {};
        assert(coeff(0) == M(0));
        Terms terms;
        if (sparse(n, 48, terms)) return sparse_fps_exp(n, terms);

        Products work;
        F y = solve_packed<true>(*this, M(1), n, work);
        if (!y.empty()) return y;
        F d(std::min(n, len()));
        for (int i = 1; i < d.len(); ++i) d[i] = (*this)[i] * M::raw(i);
        return solve_dense(d, M(1), n, work);
    }
    F exp() const { return exp(len()); }

    F pow(long long k, int n) const {
        assert(k >= 0 && n >= 0);
        if (!n) return {};
        if (!k) {
            F one(n);
            one[0] = 1;
            return one;
        }
        if (k == 1) return pre(n);
        if (k == 2) return mul_trunc(*this, n);
        int s = 0;
        while (s < std::min(n, len()) && (*this)[s] == M(0)) ++s;
        if (s == len() || s > (n - 1) / k) return F(n);
        const int shift = int(s * k), size = n - shift;
        if (size <= M::mod() && k % M::mod() == 0 && convolution_detail::prime(M::mod())) {
            // 素数体では f(x)^p = f(x^p)。
            F y(n);
            y[shift] = (*this)[s].pow(k);
            return y;
        }
        F tail;
        if (s) tail.assign(this->begin() + s, this->begin() + s + std::min(size, len() - s));
        const F& a = s ? tail : *this;
        Terms terms;
        if (size <= M::mod() && a.sparse(size, 32, terms))
            return sparse_power(terms, a[0], a[0].pow(k), M(k), size) << shift;
        // 積分が定義できないとき、または少数の積で済むときは二進累乗する。
        int cost = 0;
        for (auto t = k; t > 1; t >>= 1) cost += (t & 1) ? 5 : 2;
        if (size > M::mod() || cost <= 9) {
            Products work;
            F base = s ? std::move(tail) : F(this->begin(), this->begin() + std::min(size, len()));
            F y;
            while (k) {
                if (k & 1) {
                    if (y.empty()) y = base;
                    else y = work.part(y, base, int(std::min<long long>(size, 1LL * y.len() + base.len() - 1)));
                }
                k >>= 1;
                if (k) base = work.part(base, base, int(std::min<long long>(size, 2LL * base.len() - 1)));
            }
            y.resize(size);
            return std::move(y) << shift;
        }
        Products work;
        F d;
        const M exponent = k;
        if (!a.template dense_log<Products::Mode::Power>(d, size, work, exponent)) {
            d.resize(std::min(size, a.len()));
            for (int i = 1; i < d.len(); ++i) d[i] = (exponent * M::raw(i)) * a[i];
            d = d.divide(a, size, work);
        }
        M c = a[0].pow(k);
        F y = solve_packed<false>(d, c, size, work);
        if (y.empty()) y = solve_dense(d, c, size, work);
        return std::move(y) << shift;
    }
    F pow(long long k) const { return pow(k, len()); }

    std::optional<F> sqrt(int n) const {
        assert(n >= 0);
        if (!n) return F{};
        assert(M::mod() % 2 == 1);
        int s = 0;
        while (s < std::min(n, len()) && (*this)[s] == M(0)) ++s;
        if (s == n || s == len()) return F(n);
        if (s & 1) return std::nullopt;
        const auto r = fps_detail::constant_root((*this)[s]);
        if (!r) return std::nullopt;
        const int size = n - s;
        const M half = M(2).inv();
        F tail;
        if (s) tail.assign(this->begin() + s, this->begin() + std::min(n, len()));
        const F& a = s ? tail : *this;
        F g{*r};
        Terms terms;
        if (size <= M::mod() && a.sparse(size, 24, terms)) {
            g = sparse_power(terms, a[0], *r, half, size);
        } else {
            F h{r->inv()};
            g.reserve(size);
            h.reserve(size / 2);
            Products work;
            work.prepare(size);
            while (g.len() < size) {
                const int m = g.len(), k = std::min(m, size - m);
                const int next = std::min(m, size - m - k - m);
                if (work.template step<true>(a, g, h, k, next)) continue;
                // g + (a - g^2)/(2g)。h は g の逆数の下位 m 項。
                auto e = work.part(g, g, k, m);
                for (int i = 0; i < k; ++i) e[i] = (a.coeff(m + i) - e[i]) * half;
                auto t = work.part(e, h, k);
                g.insert(g.end(), t.begin(), t.end());
                if (next > 0) work.extend_inverse(g, h, next);
            }
        }
        if (s) {
            g <<= s / 2;
            g.resize(n);
        }
        return g;
    }
    std::optional<F> sqrt() const { return sqrt(len()); }

    // 多項式除算は最高次側から行う。商と余りはどちらも末尾の 0 を除く。
    std::pair<F, F> divmod(const F& b) const {
        int n = len(), m = b.len();
        while (n && (*this)[n - 1] == M(0)) --n;
        while (m && b[m - 1] == M(0)) --m;
        assert(m > 0);
        if (n < m) return {F{}, pre(n)};
        const int k = n - m + 1;
        F q, r;
        if (std::min(k, m) <= 32) {
            q.resize(k);
            r = pre(n);
            const M scale = b[m - 1].inv();
            for (int i = k - 1; i >= 0; --i) {
                q[i] = r[i + m - 1] * scale;
                for (int j = 0; j < m - 1; ++j) r[i + j] -= q[i] * b[j];
            }
            r.resize(m - 1);
        } else {
            F y(b.rend() - m, b.rend() - m + std::min(m, k));
            Products work;
            int w = 256;
            while (w < m && w < k / 2) w *= 2;
            Terms terms;
            if (w >= m && w <= k / 2 && work.can_split(w, w) && !y.sparse(m, 32, terms)) {
                work.prepare(2 * w, 3);
                work.divide_blocks(*this, y, y.inverse(w, work), q, r, k, w);
            } else {
                F x(this->rend() - n, this->rend() - n + k);
                q = x.divide(y, k, work);
                std::reverse(q.begin(), q.end());
                if (!work.remainder(*this, b, q, r, m)) r = pre(m - 1) - work.part(q, b, m - 1);
            }
        }
        r.shrink();
        return {std::move(q), std::move(r)};
    }
    friend F operator/(const F& a, const F& b) { return a.divmod(b).first; }
    friend F operator%(const F& a, const F& b) { return a.divmod(b).second; }

    F taylor_shift(M c) const {
        const int n = len();
        assert(n <= M::mod());
        if (n <= 1 || c == M(0)) return *this;
        constexpr auto mod = convolution_detail::FixedMod<M>::value;
        if constexpr (convolution_detail::capacity<mod>) {
            if (n >= 1024 && unsigned(n) <= convolution_detail::capacity<mod> / 2)
                return shift_dense(c);
        }
        F a(n), b(n), ifact(n);
        M fact = 1;
        for (int i = 0; i < n; ++i) {
            if (i) fact *= M::raw(i);
            a[n - 1 - i] = (*this)[i] * fact;
        }
        ifact[n - 1] = fact.inv();
        for (int i = n - 1; i; --i) ifact[i - 1] = ifact[i] * M::raw(i);
        M p = 1;
        for (int i = 0; i < n; ++i) {
            b[i] = p * ifact[i];
            p *= c;
        }
        a = a.mul_trunc(b, n);
        for (int i = 0; i < n; ++i) ifact[i] *= a[n - 1 - i];
        return ifact;
    }

    // 因子を受け取るごとに、次数が近い積をまとめる。
    class Product {
        using U = std::uint32_t;
        using W = std::uint64_t;
        using V = std::vector<U>;
        static constexpr U p = convolution_detail::FixedMod<M>::value;
        std::array<V, 32> bins;
        std::array<int, 32> sizes{};
        std::array<bool, 32> cached{};
        V a;
        M scalar = 1;
        bool empty_factor = false;

        static void ensure(V& v, int n) {
            if (int(v.size()) < n) v.resize(n);
        }

        // p <= 10^9+7 なら 17 項までの積和は 64 bit に収まる。
        template<int D>
        static void equal_small(U* x, const U* y) {
            alignas(64) W t[2 * D + 1]{};
            for (int i = 0; i <= D; ++i) {
                if constexpr (D == 32)
                    if (i == 16) for (int k = 16; k < 48; ++k) t[k] %= p;
                for (int k = 0; k < D; ++k) t[i + k] += W(x[i]) * y[k];
                t[i + D] = W(x[i]) * y[D];
            }
            for (int i = 0; i <= 2 * D; ++i) x[i] = t[i] % p;
        }

        // 一次因子は平衡木でまとめる（通常 32 個、AVX2 では 64 個ずつ 4 組）。余りは小さい積の次数をそろえるのに使う。
        static constexpr bool batch = p && p <= 1000000007;
        std::array<U, 512> linears{};
        int count = 0;

#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__)) && !defined(CONVOLUTION_PORTABLE)
        // 4 本の独立な積を 64 bit の列に置き、各段ごとに Montgomery 還元する。
        template<int D>
        __attribute__((target("avx2"))) static void stage(__m256i* x) {
            using X = __m256i;
            constexpr U inv = [] {
                U r = p;
                for (int i = 0; i < 5; ++i) r *= 2u - r * p;
                return r;
            }();
            const X m = _mm256_set1_epi32(p), m2 = _mm256_set1_epi32(2 * p);
            const X pinv = _mm256_set1_epi32(inv);
            for (int l = 0; l < 128; l += 4 * D) {
                X* a = x + l;
                X* b = a + 2 * D;
                X t[2 * D + 1]{};
                for (int i = 0; i <= D; ++i) {
                    // 12p² + 2^32 p < 2^64。上位 32 bit だけから p の倍数を除く。
                    if constexpr (D == 32) {
                        if (i == 12 || i == 24) for (int k = i; k < i + D; ++k) {
                            X u = _mm256_srli_epi64(t[k], 32);
                            u = _mm256_min_epu32(u, _mm256_sub_epi32(u, m2));
                            u = _mm256_min_epu32(u, _mm256_sub_epi32(u, m));
                            t[k] = _mm256_blend_epi32(t[k], _mm256_slli_epi64(u, 32), 0xaa);
                        }
                    }
                    for (int k = 0; k < D; ++k)
                        t[i + k] = _mm256_add_epi64(t[i + k], _mm256_mul_epu32(a[i], b[k]));
                    t[i + D] = _mm256_mul_epu32(a[i], b[D]);
                }
                for (int i = 0; i <= 2 * D; ++i) {
                    X q = _mm256_mul_epu32(_mm256_mul_epu32(t[i], pinv), m);
                    X h = _mm256_srli_epi64(t[i], 32);
                    if constexpr (D >= 16) h = _mm256_min_epu32(h, _mm256_sub_epi32(h, m2));
                    X u = _mm256_sub_epi32(_mm256_add_epi32(h, m), _mm256_srli_epi64(q, 32));
                    if constexpr (D >= 4) u = _mm256_min_epu32(u, _mm256_sub_epi32(u, m2));
                    a[i] = _mm256_min_epu32(u, _mm256_sub_epi32(u, m));
                }
            }
            if constexpr (D < 32) stage<2 * D>(x);
        }

        // 同じ次数 D の因子を 4 列で集めて 64 次の積を 4 組作る。
        std::array<V, 3> small;
        std::array<int, 3> used{};

        template<int D>
        __attribute__((target("avx2"))) static void four_products(U* buf) {
            __m256i x[128];
            if constexpr (D == 1) {
                for (int i = 0; i < 64; ++i) {
                    __builtin_memcpy(x + 2 * i, buf + 8 * i, 32);
                    x[2 * i + 1] = _mm256_srli_epi64(x[2 * i], 32);
                }
            } else {
                for (int i = 0; i < 64 / D; ++i)
                    for (int j = 0; j <= D; ++j) {
                        __m128i v;
                        __builtin_memcpy(&v, buf + 4 * ((D + 1) * i + j), 16);
                        x[2 * D * i + j] = _mm256_cvtepu32_epi64(v);
                    }
            }
            stage<D>(x);
            for (int i = 0; i < 65; ++i) {
                W words[4];
                __builtin_memcpy(words, x + i, 32);
                for (int j = 0; j < 4; ++j) buf[65 * j + i] = U(words[j]);
            }
        }

        template<int D>
        void flush(U* data) {
            four_products<D>(data);
            // 各組で 64/D - 1 回の Montgomery 還元を行った分を戻す。
            constexpr U restore = convolution_detail::power((W(1) << 32) % p, 256 / D - 4, p);
            scalar *= M::raw(restore);
            for (int j = 0; j < 4; ++j) {
                ensure(a, 65);
                std::copy_n(data + 65 * j, 65, a.data());
                carry(65);
            }
        }

        template<int D>
        void pack() {
            constexpr int s = D == 2 ? 0 : D == 4 ? 1 : 2;
            auto& v = small[s];
            ensure(v, (256 / D) * (D + 1));
            int i = used[s]++;
            U* q = v.data() + 4 * (D + 1) * (i / 4) + i % 4;
            for (int j = 0; j <= D; ++j) q[4 * j] = a[j];
            if (used[s] == 256 / D) {
                used[s] = 0;
                flush<D>(v.data());
            }
        }
#endif

        template<int D>
        void merge_linear() {
            for (int i = 0; i < 64; i += 4 * D)
                equal_small<D>(linears.data() + i, linears.data() + i + 2 * D);
            if constexpr (D < 16) merge_linear<D * 2>();
        }
        void linear(U c, U d) {
            linears[2 * count] = c;
            linears[2 * count + 1] = d;
            if (++count < 32) return;
#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__)) && !defined(CONVOLUTION_PORTABLE)
            if constexpr (batch && (p & 1)) {
                if (__builtin_cpu_supports("avx2")) {
                    if (count < 256) return;
                    count = 0;
                    return flush<1>(linears.data());
                }
            }
#endif
            merge_linear<1>();
            ensure(a, 33);
            std::copy_n(linears.data(), 33, a.data());
            count = 0;
            carry(33);
        }
        int complete(int n) {
            const int need = n == 4 ? 1 : (6 <= n && n <= 8 ? 9 - n : 0);
            if (!need || count < need) return n;
            ensure(a, n + need);
            for (int l = 0; l < need; ++l) {
                --count;
                const U c = linears[2 * count], d = linears[2 * count + 1];
                a[n] = W(a[n - 1]) * d % p;
                for (int i = n - 1; i; --i) a[i] = (W(a[i]) * c + W(a[i - 1]) * d) % p;
                a[0] = W(a[0]) * c % p;
                ++n;
            }
            return n;
        }

        // 次数が (2^(j-1), 2^j] の積 2 個を掛けると必ず次の段に移る。
        void carry(int n) {
            int saved = 0;
            if constexpr (batch) n = complete(n);
#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__)) && !defined(CONVOLUTION_PORTABLE)
            if constexpr (batch && (p & 1)) {
                if (n <= 9 && __builtin_cpu_supports("avx2")) {
                    if (n == 3) return pack<2>();
                    if (n == 5) return pack<4>();
                    if (n == 9) return pack<8>();
                }
            }
#endif
            int j = n == 2 ? 0 : 32 - __builtin_clz(unsigned(n - 2));
            // 繰り上がり先で計算し、大きな積と部分変換のコピーを避ける。
            int dst = j;
            while (dst < 31 && sizes[dst]) ++dst;
            V& a = bins[dst];
            int words = n;
            if constexpr (convolution_detail::capacity<p> && p < (1u << 30)) {
                if (dst > j && 7 <= dst && dst <= 20 && U(1 << dst) <= convolution_detail::capacity<p> &&
                    convolution_detail::Ntt<p>::can_fuse(1 << dst)) words = (2 << dst) + 1;
            }
            ensure(a, words);
            std::copy_n(this->a.data(), n, a.data());
            for (; sizes[j]; ++j) {
                V& b = bins[j];
                const int m = sizes[j];
                constexpr U cap = convolution_detail::capacity<p>;
                const int len = convolution_detail::length(n, m, std::max(1u << 24, cap));
                sizes[j] = 0;
                const bool reuse = saved && cached[j];
                saved = 0;
                if constexpr (p && p < (1u << 30)) {
                    if (j == 0) {
                        ensure(a, 3);
                        a[2] = W(a[1]) * b[1] % p;
                        a[1] = (W(a[0]) * b[1] + W(a[1]) * b[0]) % p;
                        a[0] = W(a[0]) * b[0] % p;
                        n = 3;
                        continue;
                    }
                    if (j <= 5) {
                        ensure(a, len);
                        if constexpr (p <= 1000000007) {
                            if (n == m && n == (1 << j) + 1) {
                                switch (j) {
                                    case 1: equal_small<2>(a.data(), b.data()); break;
                                    case 2: equal_small<4>(a.data(), b.data()); break;
                                    case 3: equal_small<8>(a.data(), b.data()); break;
                                    case 4: equal_small<16>(a.data(), b.data()); break;
                                    case 5: equal_small<32>(a.data(), b.data()); break;
                                }
                                n = len;
                                continue;
                            }
                        }
                        W t[65]{};
                        for (int i = 0; i < n; ++i) {
                            for (int k = 0; k < m; ++k) t[i + k] += W(a[i]) * b[k];
                            if ((i & 15) == 15 && i + 1 < n)
                                for (int k = i + 1; k < i + m; ++k) t[k] %= p;
                        }
                        for (int i = 0; i < len; ++i) a[i] = t[i] % p;
                        n = len;
                        continue;
                    }
                    if constexpr (cap) {
                        using Ntt = convolution_detail::Ntt<p>;
                        const int z = 2 << j;
                        if (U(z) <= cap && Ntt::can_fuse(z)) {
                            if (z <= (1 << 20)) {
                                ensure(a, 2 * z + 1);
                                ensure(b, z + 1);
                                Ntt::tree_product(a.data(), b.data(), z, n, m, reuse);
                                n = len;
                                scalar *= M::raw((W(1) << 32) % p);
                                saved = 2 * z + 1;
                                continue;
                            }
                            ensure(a, z + 1);
                            ensure(b, z);
                            // 次数和が z のとき、定数項に折り返す最高次係数を分離する。
                            const U high = len > z ? W(a[n - 1]) * b[m - 1] % p : 0;
                            std::fill(a.data() + n, a.data() + (n <= z / 2 ? z / 2 : z), 0);
                            std::fill(b.data() + m, b.data() + (m <= z / 2 ? z / 2 : z), 0);
                            Ntt::fused(a.data(), b.data(), z, n, m);
                            if (len > z) {
                                a[z] = high;
                                a[0] = (a[0] < high ? a[0] + p : a[0]) - high;
                            }
                            n = len;
                            continue;
                        }
                    }
                }
                a.resize(n);
                b.resize(m);
                if constexpr (p) a = ::convolution<p>(a, b);
                else a = ::convolution_mod(a, b, M::mod());
                n = len;
            }
            cached[j] = saved != 0;
            sizes[j] = n;
        }

    public:
        // src[0..n) はすべて [0, M::mod()) に正規化済み。
        void push_reduced(const U* src, int n) {
            assert(n >= 0);
            if (!n) empty_factor = true;
            if (empty_factor) return;
            if (n == 1) { scalar *= M::raw(src[0]); return; }
            if constexpr (batch) if (n == 2) return linear(src[0], src[1]);
            ensure(a, n);
            std::copy_n(src, n, a.data());
            carry(n);
        }
        void push(const F& f) {
            if (f.empty()) empty_factor = true;
            if (empty_factor) return;
            if (f.size() == 1) { scalar *= f[0]; return; }
            if constexpr (batch) if (f.size() == 2) return linear(f[0].val(), f[1].val());
            ensure(a, f.len());
            for (int i = 0; i < f.len(); ++i) a[i] = f[i].val();
            carry(f.len());
        }
        F finish() const {
            if (empty_factor) return {};
            F result;
            for (int i = 0; i < count; ++i) {
                F t{M::raw(linears[2 * i]), M::raw(linears[2 * i + 1])};
                if (result.empty()) result = std::move(t);
                else result *= t;
            }
#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__)) && !defined(CONVOLUTION_PORTABLE)
            if constexpr (batch && (p & 1)) for (int s = 0; s < 3; ++s) {
                if (!used[s]) continue;
                const int d = 2 << s;
                F t(d + 1);
                for (int i = 0; i < used[s]; ++i) {
                    const U* q = small[s].data() + 4 * (d + 1) * (i / 4) + i % 4;
                    for (int j = 0; j <= d; ++j) t[j] = M::raw(q[4 * j]);
                    if (result.empty()) result = t;
                    else result *= t;
                }
            }
#endif
            for (int j = 0; j < 32; ++j) if (sizes[j]) {
                F b(sizes[j]);
                for (int i = 0; i < sizes[j]; ++i) b[i] = M::raw(bins[j][i]);
                if (result.empty()) result = std::move(b);
                else result *= b;
            }
            if (result.empty()) return F{scalar};
            if (scalar != M(1)) result *= scalar;
            return result;
        }
    };

    static F product(std::vector<F> polys) {
        Product acc;
        for (const F& f : polys) acc.push(f);
        return acc.finish();
    }
};

template<class Mint = ModInt998244353>
using FPS = FormalPowerSeries<Mint>;

#endif // FormalPowerSeries_HPP
