#ifndef SparseFPSExp_HPP
#define SparseFPSExp_HPP

#include <algorithm>
#include <cstdint>
#include <numeric>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

#include "ModInt.hpp"

#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__)) && !defined(MODINT_PORTABLE)
namespace sparse_fps_detail {

// D = x*d/dx, A = Df。16 項の区間の先頭を i とし、区間の係数を G、
// 区間より前からの寄与を H とすると (i+D)G = AG+H (mod x^16)。
// F = exp(f), Q = 1/F により G = F (i+D)^(-1) Q H。左右の積は固定行列。
enum class Path { Direct, Composed, Far };

template<class Mint>
struct Block16 {
    using V = __m256i;
    using Mul = modular::detail::BatchMul;
    struct Column { V lo[2], hi[2]; };
    Column left[16], right[16];
    Mul op;

    __attribute__((target("avx2")))
    static void pack(Column& col, const Mint* a) {
        for (int j = 0; j < 2; ++j) {
            col.lo[j] = Mul::load(a + 8 * j);
            col.hi[j] = _mm256_srli_epi64(col.lo[j], 32);
        }
    }

    __attribute__((target("avx2")))
    void prepare(const std::vector<std::pair<int, Mint>>& terms, bool compose) {
        op = Mul::make(Mint::mod());

        // 左の積と除算で R を 2 回、右の積で 1 回消費する。
        if (terms.front().first >= 16) return;
        const Mint R = 1ULL << 32;
        Mint f[16]{}, q[16]{};
        f[0] = 1;
        q[0] = R * R;
        for (int i = 1; i < 16; ++i) {
            for (auto [j, a] : terms) {
                if (j > i) break;
                f[i] += a * f[i - j];
                q[i] -= a * q[i - j];
            }
            const Mint t = Mint(i).inv();
            f[i] *= t;
            q[i] *= t;
        }
        // C は直前の出力 G から QH を作る変換。列 h は G[15-h] の寄与。
        Mint c[16][16]{};
        const int d = terms.back().first;
        for (int h = 0; h < d; ++h) {
            for (auto [j, a] : terms) {
                if (j <= h) continue;
                for (int i = j - h - 1; i < 16; ++i) c[h][i] += a * q[i - (j - h - 1)];
            }
        }
        // G = F K とすると、次の区間には C F K だけを渡せばよい。
        // 出力 G を復元する行列 F は下三角。4 行ずつ連続して使う順に並べる。
        for (int h = 0; h < 16; ++h) {
            Mint a[16]{}, b[16]{};
            if (compose) {
                for (int k = 0; k < d && k <= h; ++k)
                    for (int i = 0; i < 16; ++i) a[i] += f[h - k] * c[k][i];
                pack(left[h], a);
            } else if (h < d) {
                pack(left[h], c[h]);
            }
            for (int i = h; i < 16; ++i) {
                // 各 8 行を 0,4,1,5,2,6,3,7 の順にすると lo と hi が各 4 行に対応する。
                const int row = (i & 8) + 2 * (i & 3) + ((i & 4) >> 2);
                b[row] = f[i - h] * R;
            }
            pack(right[h], b);
        }
    }

    // R=2^32, m<R/4。積和 s<16m^2<R^2 の最上位ビットが立てば 2mR を引く。
    // すると s < min(16m^2, R^2/2) < 3mR。補正を足しても 64 bit に収まる。
    __attribute__((target("avx2")))
    V reduce(V s, bool full = true) const {
        // 2mR を引いても下位 32 bit は変わらない。
        const V t = _mm256_mul_epu32(s, op.neg_inv);
        // 積が 12 個以下なら s + mR < 4mR なので補正を省ける。
        if (full) {
            V high = _mm256_cmpgt_epi64(_mm256_setzero_si256(), s);
            s = _mm256_sub_epi64(s, _mm256_and_si256(high, _mm256_slli_epi64(op.m, 33)));
        }
        return _mm256_add_epi64(s, _mm256_mul_epu32(t, op.m));
    }

    // s = hi*R + lo。先に v = inv/R (mod m) を求め、(hi*inv + lo*v)/R を計算する。
    // v <= m、hi, lo < R より中間値は 2mR 未満、Montgomery 剰余後は 3m 未満。
    __attribute__((target("avx2"), always_inline))
    inline V divide(V s, V inv) const {
        V v = _mm256_mul_epu32(_mm256_mul_epu32(inv, op.neg_inv), op.m);
        // inv は下位 32 bit だけ使う。0 < inv < m より補正で必ず繰り上がる。
        v = _mm256_add_epi64(_mm256_srli_epi64(v, 32), _mm256_set1_epi64x(1));
        V z = _mm256_add_epi64(_mm256_mul_epu32(_mm256_srli_epi64(s, 32), inv),
                                _mm256_mul_epu32(s, v));
        return _mm256_add_epi64(z, _mm256_mul_epu32(_mm256_mul_epu32(z, op.neg_inv), op.m));
    }

    template<bool First, Path path>
    __attribute__((target("avx2"), always_inline))
    inline void apply(Mint* dst, const Mint* src, const Mint* inv, int d,
                      const std::pair<int, Mint>* far = nullptr, V* lanes = nullptr) const {
        constexpr bool Wide = path == Path::Far;
        constexpr bool Short = path == Path::Direct;
        V x[2]{}, y[2]{};
        const Column* mat = First ? left : right;
        #pragma GCC unroll 16
        for (int h = 0; h < (First ? (Short ? 8 : d) : 16); ++h) {
            if (Short && First && h >= d) break;
            V a;
            if constexpr (Short) {
                const int k = First ? 15 - h : h;
                a = _mm256_permutevar8x32_epi32(lanes[k / 8], _mm256_set1_epi32(k % 8));
            } else {
                a = _mm256_set1_epi32(Wide ? far[h].second.val() : src[First ? -1 - h : h].val());
            }
            for (int j = 0; j < 2; ++j) {
                if (!First && h >= 8 * (j + 1)) continue;
                V lo, hi;
                if constexpr (Wide) {
                    lo = Mul::load(src - far[h].first + 8 * j);
                    hi = _mm256_srli_epi64(lo, 32);
                } else {
                    lo = mat[h].lo[j];
                    hi = mat[h].hi[j];
                }
                if (First || h < 8 * j + 4)
                    x[j] = _mm256_add_epi64(x[j], _mm256_mul_epu32(lo, a));
                y[j] = _mm256_add_epi64(y[j], _mm256_mul_epu32(hi, a));
            }
        }
        for (int part = 0; part < 2; ++part) {
            // d <= 8 では次の区間が読むのは後半の 8 項だけ。先に復元する。
            const int j = Short && !First ? 1 - part : part;
            V z;
            if constexpr (First && !Wide) {
                V v = Mul::load(inv + 8 * j);
                V lo = divide(x[j], v);
                V hi = divide(y[j], _mm256_srli_epi64(v, 32));
                z = _mm256_blend_epi32(_mm256_srli_epi64(lo, 32), hi, 0xaa);
            } else {
                V lo = reduce(x[j], First);
                V hi = reduce(y[j], First || j == 1);
                z = _mm256_blend_epi32(_mm256_srli_epi64(lo, 32), hi, 0xaa);
            }
            if constexpr (Wide) z = op.mul(z, Mul::load(inv + 8 * j));
            else z = _mm256_min_epu32(z, _mm256_sub_epi32(z, _mm256_add_epi32(op.m, op.m)));
            if constexpr (!First)
                z = _mm256_permutevar8x32_epi32(z, _mm256_setr_epi32(0, 2, 4, 6, 1, 3, 5, 7));
            if constexpr (Short) lanes[j] = _mm256_min_epu32(z, _mm256_sub_epi32(z, op.m));
            if constexpr (!Short || !First) op.store(dst + 8 * j, z);
        }
    }
};

template<class Mint>
__attribute__((target("avx2")))
void dense(std::vector<Mint>& g, const std::vector<std::pair<int, Mint>>& terms) {
    Block16<Mint> kernel;
    const int n = int(g.size()), d = terms.back().first;
    // 最小次数が 16 以上なら区間内に依存がなく、H を直接求めて i+D で割る。
    const bool wide = terms.front().first >= 16;
    // 次数が小さいと C の非零列が少なく、合成でかえって乗算が増える。
    const bool compose = !wide && d > 8;
    kernel.prepare(terms, compose);
    // 最初の区間は g[1] から。直前は g[0] = 1 だけなので F K = K = x^15。
    alignas(32) Mint state[16]{};
    state[15] = 1;
    std::pair<int, Mint> far[16];
    if (wide) {
        const Mint R = 1ULL << 32;
        for (int h = 0; h < int(terms.size()); ++h)
            far[h] = {terms[h].first, terms[h].second * (R * R)};
    }
    // 直接計算では未計算の出力領域を逆元表に使い、読んだ順に答えで上書きする。
    if (!wide && !compose) {
        modular::detail::inverse_sequence_avx2(g.data(), n);
        __m256i lanes[2]{_mm256_setzero_si256(), _mm256_setr_epi32(0, 0, 0, 0, 0, 0, 0, 1)};
        int i = 1;
        for (; i + 16 <= n; i += 16) {
            kernel.template apply<true, Path::Direct>(
                nullptr, nullptr, g.data() + i, d, nullptr, lanes);
            kernel.template apply<false, Path::Direct>(
                g.data() + i, nullptr, nullptr, 16, nullptr, lanes);
        }
        for (; i < n; ++i) {
            unsigned long long sum = 0;
            for (auto [j, x] : terms) sum += 1ULL * x.val() * g[i - j].val();
            g[i] *= Mint(sum);
        }
        return;
    }
    int count = 0;
    std::vector<Mint> a;
    for (int l = 1; l < n; l += 4096) {
        const int r = std::min(n, l + 4096);
        a.resize(r - l);
        for (int i = l; i < r; ++i) a[i - l] = Mint::raw(i);
        const auto inv = batch_inv(a);
        for (int i = l; i < r;) {
            int end = r;
            if (wide) {
                while (count < int(terms.size()) && terms[count].first <= i) ++count;
                if (count < int(terms.size())) end = std::min(end, terms[count].first);
                for (; i + 16 <= end; i += 16)
                    kernel.template apply<true, Path::Far>(g.data() + i, g.data() + i, inv.data() + (i - l), count, far);
            } else {
                // 4096 は 16 の倍数なので、端数処理は最後の区間だけ。
                for (; i + 16 <= end; i += 16) {
                    kernel.template apply<true, Path::Composed>(state, state + 16, inv.data() + (i - l), 16);
                    kernel.template apply<false, Path::Composed>(g.data() + i, state, inv.data() + (i - l), 16);
                }
            }
            for (; i < end; ++i) {
                unsigned long long sum = 0;
                for (auto [j, x] : terms) {
                    if (j > i) break;
                    sum += 1ULL * x.val() * g[i - j].val();
                }
                g[i] = Mint(sum) * inv[i - l];
            }
        }
    }
}

} // namespace sparse_fps_detail
#endif

namespace sparse_fps_detail {

// j f_j を係数として保持。積和が 64 bit に収まる範囲では剰余をまとめる。
template<class Mint>
void scalar(std::vector<Mint>& g, const std::vector<std::pair<int, Mint>>& a) {
    const int n = int(g.size()), d = a[0].first, k = int(a.size());
    const int limit = Mint::mod() <= (1 << 30) ? 16 : 4;
    constexpr int block = 4096;
    std::vector<Mint> indices;
    int active = 0;
    std::vector<int> nonzero;
    std::size_t cursor[16]{};
    if (d >= block && k <= limit) nonzero.push_back(0);
    for (int l = d; l < n;) {
        const int r = l + std::min(block, n - l);
        if (d >= block && k <= limit) {
            // 参照先は全て確定済み。積和が 0 の位置では除算が不要。
            std::uint64_t sums[block] = {};
            // 非零の要素が少ない間は、次数ごとに未処理の位置だけをたどる。
            const bool sparse = nonzero.size() <= std::size_t(n / 32);
            bool changed = false;
            for (int t = 0; t < k; ++t) {
                const auto [j, c] = a[t];
                if (j >= r) break;
                if (sparse) {
                    auto& pos = cursor[t];
                    while (pos < nonzero.size() && nonzero[pos] < r - j) {
                        const int i = nonzero[pos++];
                        sums[i + j - l] += std::uint64_t(c.val()) * g[i].val();
                        changed = true;
                    }
                } else {
                    for (int i = std::max(l, j); i < r; ++i)
                        sums[i - l] += std::uint64_t(c.val()) * g[i - j].val();
                    changed = true;
                }
            }
            if (!changed) {
                l = r;
                continue;
            }
            indices.clear();
            for (int i = l; i < r; ++i)
                if (sums[i - l]) indices.push_back(Mint::raw(i));
            auto inv = batch_inv(indices);
            for (std::size_t t = 0; t < indices.size(); ++t) {
                const int i = indices[t].val();
                g[i] = Mint(sums[i - l]) * inv[t];
                if (sparse && g[i] != Mint(0)) nonzero.push_back(i);
            }
        } else {
            indices.resize(r - l);
            std::iota(indices.begin(), indices.end(), Mint::raw(l));
            const auto inv = batch_inv(indices);
            for (int i = l; i < r;) {
                while (active < k && a[active].first <= i) ++active;
                const int end = active == k ? r : std::min(r, a[active].first);
                if (active <= limit) {
                    // 直近の係数以外を先に計算し、直近の係数への依存を短くする。
                    for (; i < end; ++i) {
                        std::uint64_t s = 0;
                        for (int j = active - 1; j > 0; --j)
                            s += std::uint64_t(a[j].second.val()) * g[i - a[j].first].val();
                        const auto v = inv[i - l];
                        g[i] = Mint(std::uint64_t(Mint(s).val()) * v.val() +
                                    std::uint64_t((a[0].second * v).val()) * g[i - d].val());
                    }
                } else {
                    for (; i < end; ++i) {
                        Mint s = 0;
                        for (int j = 0; j < active; ++j)
                            s += a[j].second * g[i - a[j].first];
                        g[i] = s * inv[i - l];
                    }
                }
            }
        }
        l = r;
    }
}

template<class Mint>
void solve(std::vector<Mint>& g, const std::vector<std::pair<int, Mint>>& a) {
#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__)) && !defined(MODINT_PORTABLE)
    if constexpr (modular::detail::native<Mint> && sizeof(Mint) == 4 &&
                  std::is_trivially_copyable_v<Mint>) {
        const bool nearby = a.back().first <= 16;
        const bool separate = 16 <= a.front().first && a.front().first < 4096;
        if (g.size() >= 4096 && a.size() <= 16 && (nearby || separate) &&
            Mint::mod() < (1 << 30) && (Mint::mod() & 1) && __builtin_cpu_supports("avx2")) {
            sparse_fps_detail::dense(g, a);
            return;
        }
    }
#endif
    sparse_fps_detail::scalar(g, a);
}
} // namespace sparse_fps_detail

// exp(f) mod x^n。法は素数、0 <= n <= mod。次数は正で狭義昇順。
template<class Mint>
std::vector<Mint> sparse_fps_exp(int n, const std::vector<std::pair<int, Mint>>& terms) {
    if (n < 0 || n > int(Mint::mod())) throw std::invalid_argument("invalid series length");
    std::vector<std::pair<int, Mint>> a;
    int prev = 0, step = 0;
    for (auto [j, c] : terms) {
        if (j <= prev) throw std::invalid_argument("degrees must be positive and increasing");
        prev = j;
        if (j >= n || c == Mint(0)) continue;
        step = std::gcd(step, j);
        a.emplace_back(j, c);
    }
    if (!n) return {};
    if (a.empty()) {
        std::vector<Mint> g(n);
        g[0] = 1;
        return g;
    }

    // 全次数の最大公約数が s なら、x^s を 1 変数として計算する。
    const int size = (n - 1) / step + 1;
    for (auto& [j, c] : a) {
        j /= step;
        c *= Mint::raw(j);
    }
    std::vector<Mint> g(size);
    g[0] = 1;
    sparse_fps_detail::solve(g, a);
    if (step == 1) return g;
    std::vector<Mint> expanded(n);
    for (int i = 0; i < size; ++i) expanded[i * step] = g[i];
    return expanded;
}

#endif // SparseFPSExp_HPP
