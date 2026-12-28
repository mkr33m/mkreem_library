#ifndef MKREEM_DETAIL_RECURRENCE_HPP
#define MKREEM_DETAIL_RECURRENCE_HPP

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <utility>
#include <vector>

#include "modint_traits.hpp"
#include "recurrence_ntt.hpp"

namespace recurrence_detail {
using std::size_t;
using U64 = std::uint64_t;
template<class T> using Poly = std::vector<T>;
template<class T> inline constexpr bool mint = atcoder::internal::is_modint<T>::value ||
    modular::detail::fixed<T> || modular::detail::dynamic<T>;

template<class T>
constexpr size_t ntt_limit() {
    if constexpr (atcoder::internal::is_static_modint<T>::value || modular::detail::fixed<T>) {
        if constexpr (atcoder::internal::is_prime<T::mod()>) {
            constexpr unsigned x = T::mod() - 1;
            return x & -x;
        }
    }
    return 0;
}

// modint の積を 64 bit に収まる個数だけまとめてから剰余を取る。
template<class T>
T dot(const T* a, const T* b, size_t len) {
    if constexpr (mint<T>) {
        const U64 mod = T::mod();
        const size_t block = mod <= 1000000009 ? 18 : 4;
        U64 s = 0;
        while (len > block) {
            for (size_t j = 0; j < block; ++j) s += U64(a[j].val()) * b[j].val();
            s %= mod;
            len -= block;
            a += block;
            b += block;
        }
        for (size_t j = 0; j < len; ++j) s += U64(a[j].val()) * b[j].val();
        return T::raw(int(s % mod));
    } else {
        T s(0);
        for (size_t j = 0; j < len; ++j) s = s + a[j] * b[j];
        return s;
    }
}

template<int P, class T>
auto converted_product(const Poly<T>& a, const Poly<T>& b) {
    using M = atcoder::static_modint<P>;
    Poly<M> x(a.size()), y(b.size());
    for (size_t i = 0; i < a.size(); ++i) x[i] = a[i].val();
    for (size_t i = 0; i < b.size(); ++i) y[i] = b[i].val();
    return atcoder::convolution(std::move(x), std::move(y));
}

// 通常の積は 2^23 (2^31-1)^2 未満。符号付きの積は 2^22+1 項までに制限し、
// 絶対値を 3 素数の積の 1/3 未満にして最上位の桁から符号を判定する。
template<class T>
struct Garner {
    static constexpr int p = 167772161, q = 469762049, r = 754974721;
    using Q = atcoder::static_modint<q>;
    using R = atcoder::static_modint<r>;
    const Q ip = Q(p).inv();
    const R ipq = (R(p) * q).inv();
    const T pq = T(p) * T(q);
    T combine(atcoder::static_modint<p> x, Q y, R z, bool centered = false) const {
        const auto u = x.val();
        const auto w = ((y - u) * ip).val();
        int h = int(((z - u - R(p) * w) * ipq).val());
        if (centered && h > r / 2) h -= r;
        return T(u + U64(p) * w) + pq * T(h);
    }
};

template<class T>
Poly<T> crt_product(const Poly<T>& a, const Poly<T>& b) {
    const Garner<T> crt;
    const auto x = converted_product<Garner<T>::p>(a, b);
    const auto y = converted_product<Garner<T>::q>(a, b);
    const auto z = converted_product<Garner<T>::r>(a, b);
    Poly<T> v(x.size());
    for (size_t i = 0; i < x.size(); ++i) v[i] = crt.combine(x[i], y[i], z[i]);
    return v;
}

template<class T>
Poly<T> mul(const Poly<T>& a, const Poly<T>& b) {
    if (a.empty() || b.empty()) return {};
    const size_t len = a.size() + b.size() - 1;
    if constexpr (mint<T>) {
        if constexpr (ntt_limit<T>() >= 128) {
            if (len <= ntt_limit<T>() && std::min(a.size(), b.size()) > 60) {
                if constexpr (atcoder::internal::is_static_modint<T>::value) {
                    return atcoder::convolution(a, b);
                } else {
                    const auto c = converted_product<T::mod()>(a, b);
                    Poly<T> v(len);
                    for (size_t i = 0; i < len; ++i) v[i] = T::raw(c[i].val());
                    return v;
                }
            }
        }
        if (len <= (1u << 24) && std::min(a.size(), b.size()) > 256)
            return crt_product(a, b);
    }
    Poly<T> v(len, T(0));
    for (size_t i = 0; i < a.size(); ++i)
        for (size_t j = 0; j < b.size(); ++j)
            v[i + j] = v[i + j] + a[i] * b[j];
    return v;
}

template<class T>
Poly<T> denominator(const Poly<T>& c) {
    Poly<T> q(c.size() + 1, T(1));
    for (size_t i = 0; i < c.size(); ++i) q[i + 1] = T(0) - c[i];
    return q;
}

// q[0] = 1。下位 h 項の誤差は既に 0 なので上位の補正だけを掛ける。
template<class T>
Poly<T> inverse_series(const Poly<T>& q, size_t len) {
    Poly<T> g{T(1)};
    for (size_t h = 1; h < len; h *= 2) {
        const size_t end = std::min(h * 2, len);
        Poly<T> f(q.begin(), q.begin() + std::min(end, q.size()));
        auto err = mul(f, g);
        err.resize(end, T(0));
        err.erase(err.begin(), err.begin() + h);
        const auto delta = mul(g, err);
        for (size_t i = 0; i < end - h; ++i) g.push_back(T(0) - delta[i]);
    }
    return g;
}

template<class T>
void step(Poly<T>& w, const Poly<T>& c) {
    const T hi = w.back();
    for (size_t i = w.size() - 1; i; --i) w[i] = w[i - 1] + hi * c[w.size() - 1 - i];
    w[0] = hi * c.back();
}

// 大きな次数では商を反転した多項式の積で求める。固定の乗数は最初にだけ変換する。
template<class T>
Poly<T> ntt_weights(Poly<T> w, const Poly<T>& c, U64 n, int bits) {
    const size_t d = w.size();
    size_t len = 1;
    while (len < 2 * d) len *= 2;
    Ntt<T> ntt(static_cast<int>(len));
    auto q = denominator(c);
    auto inv = inverse_series(q, d);
    std::reverse(q.begin(), q.end());
    q[d] = T(0);
    q.resize(len);
    inv.resize(len);
    ntt.transform(q);
    ntt.transform(inv);
    const T scale = T(len).inv();
    for (size_t i = 0; i < len; ++i) {
        inv[i] *= scale;
        q[i] *= scale;
    }
    Poly<T> t(len), rem(len);
    while (bits) {
        const size_t bit = n >> --bits & 1;
        std::copy_n(w.begin(), d, t.begin());
        std::fill(t.begin() + d, t.end(), T(0));
        ntt.transform(t);
        for (auto& x : t) x *= x;
        ntt.template transform<true>(t);
        for (size_t i = 0; i < d; ++i) rem[i] = t[2 * d - 1 - bit - i];
        std::fill(rem.begin() + d, rem.end(), T(0));
        ntt.transform(rem);
        for (size_t i = 0; i < len; ++i) rem[i] *= inv[i];
        ntt.template transform<true>(rem);
        std::reverse(rem.begin(), rem.begin() + d);
        std::fill(rem.begin() + d, rem.end(), T(0));
        ntt.transform(rem);
        for (size_t i = 0; i < len; ++i) rem[i] *= q[i];
        ntt.template transform<true>(rem);
        if (bit) w[0] = -rem[0] * scale;
        for (size_t i = bit; i < d; ++i) w[i] = (t[i - bit] - rem[i]) * scale;
    }
    return w;
}

// x^n mod (x^d - c[0] x^(d-1) - ... - c[d-1])。上位ビットから二乗と x 倍。
template<class T>
Poly<T> weights(const Poly<T>& c, U64 n) {
    const size_t d = c.size();
    if (!d) return {};
    Poly<T> w(d, T(0));
    U64 k = n;
    int bits = 0;
    while (k >= d) k >>= 1, ++bits;
    w[k] = T(1);
    if (!bits) return w;
    if (n - d < 8) {
        w[k] = T(0);
        w.back() = T(1);
        for (size_t i = 0; i <= n - d; ++i) step(w, c);
        return w;
    }
    if constexpr (mint<T>) {
        if constexpr (ntt_limit<T>() >= 128) {
            if (d >= 96 && d * 2 <= ntt_limit<T>()) return ntt_weights(std::move(w), c, n, bits);
        }
        if (d >= 512 && d <= (1u << 23)) {
            auto q = denominator(c);
            const auto inv = inverse_series(q, d);
            std::reverse(q.begin(), q.end());
            q.pop_back();
            while (bits) {
                auto t = mul(w, w);
                if (n >> --bits & 1) t.insert(t.begin(), T(0));
                else t.push_back(T(0));
                // 最高次側から商を求め、剰余に必要な下位 d 項だけを引く。
                Poly<T> top(t.rbegin(), t.rbegin() + d);
                auto quot = mul(top, inv);
                quot.resize(d);
                std::reverse(quot.begin(), quot.end());
                const auto sub = mul(quot, q);
                for (size_t i = 0; i < d; ++i) w[i] = t[i] - sub[i];
            }
            return w;
        }
    }
    Poly<T> t(2 * d, T(0));
    while (bits) {
        const size_t bit = n >> --bits & 1;
        std::fill(t.begin(), t.end(), T(0));
        for (size_t i = 0; i < d; ++i) {
            t[2 * i + bit] = t[2 * i + bit] + w[i] * w[i];
            T twice = w[i] + w[i];
            for (size_t j = 0; j < i; ++j) t[i + j + bit] = t[i + j + bit] + twice * w[j];
        }
        for (size_t i = 2 * d - 1 + bit; i-- > d;)
            for (size_t j = 0; j < d; ++j) t[i - 1 - j] = t[i - 1 - j] + t[i] * c[j];
        std::copy_n(t.begin(), d, w.begin());
    }
    return w;
}

// P/Q の第 n 係数。偶奇分離後に必要な内積だけ計算し、Q 側は対称性も使う。
template<class T>
T quadratic(Poly<T> p, Poly<T> q, U64 n) {
    size_t d = p.size();
    Poly<T> neg(d + 1), next_p(d), next_q(d + 1);
    while (n) {
        for (size_t i = 0; i <= d; ++i) neg[d - i] = i & 1 ? -q[i] : q[i];
        const size_t len = n / 2 < d ? size_t(n / 2 + 1) : d;
        for (size_t i = 0; i < len; ++i) {
            const size_t j = 2 * i + (n & 1), lo = j > d ? j - d : 0;
            next_p[i] = dot(p.data() + lo, neg.data() + (d + lo - j), std::min(j + 1, d) - lo);
        }
        for (size_t i = 0; i <= len; ++i) {
            const size_t j = 2 * i, lo = j > d ? j - d : 0;
            const T s = dot(q.data() + lo, neg.data() + (d + lo - j), i - lo);
            next_q[i] = s + s + q[i] * neg[d - i];
        }
        p.swap(next_p);
        q.swap(next_q);
        d = len;
        n >>= 1;
    }
    return p[0];
}

// 元の法に根が足りない場合、3 法で P(x)Q(-x), Q(x)Q(-x) を同時に計算する。
// Q(-x) の変換値は Q(x) の隣の要素。各段で元の法に戻し、次の積の上界を保つ。
template<int Mod>
struct CrtStep {
    using M = atcoder::static_modint<Mod>;
    Ntt<M> ntt;
    Poly<M> a, b;
    explicit CrtStep(int len) : ntt(len) {}

    template<class T>
    void run(const Poly<T>& p, const Poly<T>& q, size_t len, size_t bit, size_t keep) {
        a.assign(len, M(0));
        b.assign(len, M(0));
        for (size_t i = 0; i < p.size(); ++i) a[i] = p[i].val();
        for (size_t i = 0; i < q.size(); ++i) b[i] = q[i].val();
        ntt.transform(a);
        ntt.transform(b);
        for (size_t i = 0; i < len; i += 2) {
            a[i] *= b[i + 1];
            a[i + 1] *= b[i];
            b[i / 2] = b[i] * b[i + 1];
        }
        ntt.template transform<true>(a);
        b.resize(len / 2);
        // Q(x)Q(-x) は偶多項式。対の積を半分の長さの逆変換で戻す。
        ntt.template transform<true>(b);
        const M scale = M(len).inv();
        for (size_t i = 0; i < keep; ++i) a[i] = a[2 * i + bit] * scale;
        for (size_t i = 1; i < std::min(keep + 1, b.size()); ++i) b[i] *= scale + scale;
    }
};

template<class T>
T crt_nth(Poly<T> p, Poly<T> q, U64 n) {
    size_t len = 1;
    while (len < 2 * p.size()) len *= 2;
    const Garner<T> crt;
    CrtStep<Garner<T>::p> x{int(len)};
    CrtStep<Garner<T>::q> y{int(len)};
    CrtStep<Garner<T>::r> z{int(len)};
    while (p.size() > 512 && n) {
        while (len >= 4 * p.size()) len /= 2;
        const size_t keep = n / 2 < p.size() ? size_t(n / 2 + 1) : p.size();
        x.run(p, q, len, n & 1, keep);
        y.run(p, q, len, n & 1, keep);
        z.run(p, q, len, n & 1, keep);
        p.resize(keep);
        q.resize(keep + 1);
        for (size_t i = 0; i < keep; ++i) p[i] = crt.combine(x.a[i], y.a[i], z.a[i], true);
        for (size_t i = 1; i < std::min(keep + 1, len / 2); ++i)
            q[i] = crt.combine(x.b[i], y.b[i], z.b[i], true);
        if (keep == len / 2) q[keep] *= q[keep];
        n >>= 1;
    }
    return quadratic(std::move(p), std::move(q), n);
}

// 変換領域の Bostan–Mori 法。ACL の出力はビット反転順で、z と -z が隣り合う。
// 偶数番の根の値を残し、半分の長さの逆変換と正変換で奇数番だけを補う。
template<class T>
T spectral(Poly<T> p, Poly<T> q, U64 n) {
    const size_t d = p.size();
    size_t m = 1;
    while (m < d) m *= 2;
    const T inv_m = T(m).inv(), half = T(2).inv();
    const T root = T(atcoder::internal::primitive_root<T::mod()>).pow((T::mod() - 1) / (2 * m));
    Poly<T> twist(m), odd(m), scratch(m);
    twist[0] = inv_m;
    for (size_t i = 1; i < m; ++i) twist[i] = twist[i - 1] * root;
    odd[0] = half;
    T z = root.inv();
    for (size_t h = m / 2; h; h /= 2) {
        for (size_t i = 0; i < m; i += 2 * h) odd[i + h] = odd[i] * z;
        z *= z;
    }

    p.resize(2 * m);
    q.resize(2 * m);
    Ntt<T> ntt(int(2 * m));
    ntt.transform(p);
    ntt.transform(q);
    auto extend = [&](Poly<T>& f, bool denominator) {
        std::copy_n(f.begin(), m, scratch.begin());
        ntt.template transform<true>(scratch);
        // d=m のとき Q' の最高次項が定数項に重なる。奇数番の根では符号が反転する。
        if (denominator && d == m) scratch[0] = T(2 * m) - scratch[0];
        for (size_t i = 0; i < m; ++i) scratch[i] *= twist[i];
        ntt.transform(scratch);
        std::copy_n(scratch.begin(), m, f.begin() + m);
    };
    while (true) {
        for (size_t i = 0; i < m; ++i) {
            const T a = p[2 * i] * q[2 * i + 1], b = p[2 * i + 1] * q[2 * i];
            p[i] = n & 1 ? (a - b) * odd[i] : (a + b) * half;
            q[i] = q[2 * i] * q[2 * i + 1];
        }
        n >>= 1;
        if (n < m) break;
        extend(p, false);
        extend(q, true);
    }
    p.resize(m);
    q.resize(m);
    ntt.template transform<true>(p);
    ntt.template transform<true>(q);
    q[0] = T(1);
    for (size_t i = 1; i <= n; ++i) q[i] *= inv_m;
    auto g = inverse_series(q, n + 1);
    std::reverse(g.begin(), g.end());
    return dot(p.data(), g.data(), n + 1) * inv_m;
}

template<class T>
T nth(const Poly<T>& a, const Poly<T>& c, U64 n) {
    const size_t d = c.size();
    if (!d) return T(0);
    if (n < d) return a[n];
    if (d == 1) {
        T ans = a[0], p = c[0];
        for (;;) {
            if (n & 1) ans = ans * p;
            if (!(n >>= 1)) return ans;
            p = p * p;
        }
    }
    if (d == 2) {
        // x^k = u + v x。二乗の後、次のビットが 1 なら x 倍する。
        T u(0), v(1);
        U64 bit = 1;
        while (bit <= n / 2) bit *= 2;
        while (bit >>= 1) {
            const T s = v * v;
            const T x = u * u + s * c[1], y = (u + u) * v + s * c[0];
            if (n & bit) {
                u = y * c[1];
                v = x + y * c[0];
            } else {
                u = x;
                v = y;
            }
        }
        return a[0] * u + a[1] * v;
    }
    if (n - d < (mint<T> ? 48u : 8u)) {
        const Poly<T> rev(c.rbegin(), c.rend());
        if (n == d) return dot(a.data(), rev.data(), d);
        Poly<T> w(a);
        w.reserve(n + 1);
        for (size_t i = 0; i <= n - d; ++i) w.push_back(dot(w.data() + i, rev.data(), d));
        return w.back();
    }
    if constexpr (mint<T>) {
        if (d <= 3) {
            const auto w = weights(c, n);
            return dot(a.data(), w.data(), d);
        }
        // 変換長が倍増する直後は、少し長めに内積の方を使う。
        size_t cutoff = 320;
#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__)) && !defined(MKREEM_RECURRENCE_PORTABLE)
        if (__builtin_cpu_supports("avx2") && T::mod() < (1 << 30)) cutoff = 160;
#endif
        if (d < cutoff - cutoff / 3 || (cutoff * 4 / 5 < d && d < cutoff)
            || (d <= 768 && 2 * d > ntt_limit<T>())) {
            auto q = denominator(c);
            Poly<T> p(d), rev(q.rbegin(), q.rend());
            for (size_t i = 0; i < d; ++i) p[i] = dot(a.data(), rev.data() + (d - i), i + 1);
            return quadratic(std::move(p), std::move(q), n);
        }
        if constexpr (ntt_limit<T>() >= 128) {
            if (2 * d <= ntt_limit<T>()) {
                auto q = denominator(c);
                auto p = mul(a, q);
                p.resize(d);
                return spectral(std::move(p), std::move(q), n);
            }
        }
        if (d <= (1u << 22)) {
            auto q = denominator(c);
            auto p = mul(a, q);
            p.resize(d);
            return crt_nth(std::move(p), std::move(q), n);
        }
    }
    const auto w = weights(c, n);
    return dot(a.data(), w.data(), d);
}

template<class T>
Poly<T> expand(const Poly<T>& a, const Poly<T>& c, size_t len) {
    const size_t d = a.size();
    if (len <= d) return Poly<T>(a.begin(), a.begin() + len);
    if constexpr (mint<T>) {
        if (d > 96 && len - d > 96 && len <= (1u << 23)) {
            const auto q = denominator(c);
            auto p = mul(a, q);
            p.resize(d);
            auto out = mul(p, inverse_series(q, len));
            out.resize(len);
            return out;
        }
    }
    Poly<T> out(a);
    out.reserve(len);
    Poly<T> rev(c.rbegin(), c.rend());
    for (size_t i = d; i < len; ++i) out.push_back(dot(out.data() + (i - d), rev.data(), d));
    return out;
}

} // namespace recurrence_detail

#endif // MKREEM_DETAIL_RECURRENCE_HPP
