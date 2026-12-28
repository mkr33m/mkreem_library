#ifndef MATH_CONVOLUTION_HPP
#define MATH_CONVOLUTION_HPP

#include "detail/ntt.hpp"
#include <limits>
#include <stdexcept>
#include <utility>

namespace convolution_detail {
using Vec = std::vector<U>;
using L = long long;

template<class T>
U residue(T x, U mod) {
    if constexpr (!std::is_integral_v<T>) return U(x.val());
    else if constexpr (std::is_unsigned_v<T>) return U(x % mod);
    else {
        const L r = x % L(mod);
        return U(r < 0 ? r + mod : r);
    }
}

template<class T>
T make(U x) {
    if constexpr (std::is_integral_v<T>) return T(x);
    else return T::raw(int(x));
}

inline int length(std::size_t n, std::size_t m, U limit) {
    if (n > limit || m > limit || n + m - 1 > limit)
        throw std::length_error("convolution result too long");
    return int(n + m - 1);
}

// 入力は P で正規化済み、または各法へ変換する整数列。
template<U P, bool Simd, class T>
Vec multiply(const std::vector<T>& a, const std::vector<T>& b) {
    using F = Ntt<P, generator(P), U, Simd>;
    if (a.size() < b.size()) return multiply<P, Simd>(b, a);
    const int n = int(a.size()), m = int(b.size()), len = n + m - 1;
    auto read = [](T x) { return residue(x, P); };
    int z = 1;
    while (z < len) z *= 2;
    // 長さが 2 冪をわずかに超えたときは、巡回積から末尾の項を分離する。
    const int extra = len - z / 2;
    const bool fold = extra < m && W(extra) * extra <= U(z);
    if (fold) z /= 2;
    // 偏った長さでは短い側の変換を使い回し、長い側を分割する。
    int block = 1;
    while (block < 4 * m) block *= 2;
    if (block <= z / 4) {
        Vec c(len), x(block), y(block);
        std::transform(b.begin(), b.end(), y.begin(), read);
        F::template transform<false, true>(y);
        const U inv = power(block, P - 2, P);
        for (U& v : y) v = W(v) * inv % P;
        for (int i = 0; i < n; i += block - m + 1) {
            int count = std::min(block - m + 1, n - i);
            std::transform(a.begin() + i, a.begin() + i + count, x.begin(), read);
            std::fill(x.begin() + count, x.end(), 0);
            F::template transform<false, true>(x);
            for (int j = 0; j < block; ++j) x[j] = W(x[j]) * y[j] % P;
            F::template transform<true>(x);
            for (int j = 0; j < count + m - 1; ++j) {
                U t = c[i + j] + x[j];
                c[i + j] = t < P ? t : t - P;
            }
        }
        return c;
    }
    Vec x;
    x.reserve(std::max(len, z));
    x.resize(z);
    std::transform(a.begin(), a.end(), x.begin(), read);
    bool fused = false;
    if (&a == &b) {
        fused = F::fused(x, x, n, n);
        if (!fused) {
            F::template transform<false, true>(x);
            for (U& v : x) v = W(v) * v % P;
        }
    } else {
        Vec y(z);
        std::transform(b.begin(), b.end(), y.begin(), read);
        fused = F::fused(x, y, n, m);
        if (!fused) {
            F::template transform<false, true>(x);
            F::template transform<false, true>(y);
            for (int i = 0; i < z; ++i) x[i] = W(x[i]) * y[i] % P;
        }
    }
    if (!fused) F::template transform<true, true>(x);
    // 8 項の直接積を使った場合は、合成の倍率 z/8 と Montgomery 還元を同時に補正する。
    const U inv = fused ? (W(power(z / 8, P - 2, P)) << 32) % P : power(z, P - 2, P);
    x.resize(len);
    for (int i = 0; i < std::min(z, len); ++i) x[i] = W(x[i]) * inv % P;
    if (fold) {
        for (int i = 0; i < extra; ++i) {
            W s = 0;
            for (int j = 0; j < extra - i; ++j)
                s = (s + W(read(a[n - 1 - j])) * read(b[z + i - n + 1 + j])) % P;
            x[z + i] = U(s);
            x[i] = x[i] >= s ? x[i] - U(s) : x[i] + P - U(s);
        }
    }
    return x;
}

// P Q R > 2^23 (2^31-1)^2。任意法では法で正規化してから 3 素数に写す。
inline constexpr U p = 469762049, q = 754974721, r = 167772161;
inline constexpr W pq = W(p) * q;
inline W low(U x, U y) {
    constexpr U inv = power(p, q - 2, q);
    return x + W(p) * (W(y + q - x) * inv % q);
}
inline U high(W lo, U z) {
    constexpr U inv = power(pq % r, r - 2, r);
    return (z + r - lo % r) * inv % r;
}

template<U Mod, bool Simd, class T>
std::vector<T> modular(const std::vector<T>& a, const std::vector<T>& b, U mod) {
    if (a.empty() || b.empty()) return {};
    if (a.size() < b.size()) return modular<Mod, Simd>(b, a, mod);
    constexpr U cap = Mod > 2 && (Mod - 1) % 64 == 0 && prime(Mod)
        ? (Mod - 1) & (1u - Mod) : 0;
    const int len = length(a.size(), b.size(), std::max(1u << 24, cap));
    const int n = int(a.size()), m = int(b.size());
    if constexpr (Mod) mod = Mod;
    if (mod == 1) return std::vector<T>(len, make<T>(0));
    if (m == 1) {
        const U t = residue(b[0], mod);
        std::vector<T> c(n);
        for (int i = 0; i < n; ++i) c[i] = make<T>(W(residue(a[i], mod)) * t % mod);
        return c;
    }
    if (m <= (U(len) <= cap ? 32 : 96)) {
        // 64 bit に収まる個数だけ積和をまとめて剰余を取る。
        Vec u(n), v(m);
        for (int i = 0; i < n; ++i) u[i] = residue(a[i], mod);
        for (int j = 0; j < m; ++j) v[j] = residue(b[j], mod);
        std::vector<W> s(len);
        const W batch = (~W(0) - mod) / (W(mod - 1) * (mod - 1));
        for (int j = 0, k = 0; j < m; ++j) {
            for (int i = 0; i < n; ++i) s[i + j] += W(u[i]) * v[j];
            if (U(++k) == batch && j + 1 < m) {
                for (int i = j + 1; i <= j + n; ++i) s[i] %= mod;
                k = 0;
            }
        }
        std::vector<T> c(len);
        for (int i = 0; i < len; ++i) c[i] = make<T>(s[i] % mod);
        return c;
    }
    if constexpr (cap) {
        if (U(len) <= cap) {
            auto x = multiply<Mod, Simd>(a, b);
            if constexpr (std::is_same_v<T, U>) return x;
            std::vector<T> c(len);
            for (int i = 0; i < len; ++i) c[i] = make<T>(x[i]);
            return c;
        }
    }
    Vec x, y, z;
    {
        Vec u(n), v(&a == &b ? 0 : m);
        for (int i = 0; i < n; ++i) u[i] = residue(a[i], mod);
        for (int j = 0; j < int(v.size()); ++j) v[j] = residue(b[j], mod);
        const Vec& t = &a == &b ? u : v;
        x = multiply<p, Simd>(u, t);
        const W max_product = W(mod - 1) * (mod - 1);
        if (max_product > (p - 1) / U(m)) y = multiply<q, Simd>(u, t);
        if (max_product > (pq - 1) / U(m)) z = multiply<r, Simd>(u, t);
    }
    const W factor = pq % mod;
    std::vector<T> c;
    if constexpr (std::is_same_v<T, U>) c = std::move(x);
    else c.resize(len);
    for (int i = 0; i < len; ++i) {
        U first;
        if constexpr (std::is_same_v<T, U>) first = c[i];
        else first = x[i];
        W lo = y.empty() ? W(first) : low(first, y[i]);
        if (!z.empty()) lo += factor * high(lo, z[i]);
        c[i] = make<T>(lo % mod);
    }
    return c;
}

inline L signed_value(W x) {
    return x <= W(std::numeric_limits<L>::max()) ? L(x) : -1 - L(~x);
}

template<class T, class = void>
struct FixedMod : std::integral_constant<U, 0> {};
template<class T>
struct FixedMod<T, std::void_t<decltype(std::integral_constant<U, T::mod()>{})>>
    : std::integral_constant<U, T::mod()> {};

// 出力が全て long long に収まること。途中の積和は 2^64 を法としてもよい。
inline std::vector<L> exact(const std::vector<L>& a, const std::vector<L>& b) {
    if (a.empty() || b.empty()) return {};
    if (a.size() < b.size()) return exact(b, a);
    const int len = length(a.size(), b.size(), 1u << 24);
    if (b.size() <= 128) {
        std::vector<L> c(len);
        for (std::size_t j = 0; j < b.size(); ++j)
            for (std::size_t i = 0; i < a.size(); ++i)
                c[i + j] = signed_value(W(c[i + j]) + W(a[i]) * W(b[j]));
        return c;
    }
    // ||a||₁ ||b||∞ と ||a||∞ ||b||₁ の小さい方で必要な法の数を決める。
    auto bound = [](const std::vector<L>& v) {
        W mx = 0, sum = 0;
        for (L x : v) {
            const W t = x < 0 ? -W(x) : W(x);
            mx = std::max(mx, t);
            sum = std::min(pq / 2 + 1, sum + t);
        }
        return std::make_pair(mx, sum);
    };
    const auto u = bound(a), v = &a == &b ? u : bound(b);
    if (!u.first || !v.first) return std::vector<L>(len);
    auto fits = [&](W limit) {
        return u.second <= limit / v.first || v.second <= limit / u.first;
    };
    const auto x = multiply<p, true>(a, b);
    if (fits(p / 2)) {
        std::vector<L> c(len);
        for (int i = 0; i < len; ++i) c[i] = L(x[i]) - (x[i] > p / 2 ? p : 0);
        return c;
    }
    const auto y = multiply<q, true>(a, b);
    if (fits(pq / 2)) {
        std::vector<L> c(len);
        for (int i = 0; i < len; ++i) {
            W lo = low(x[i], y[i]);
            c[i] = L(lo) - (lo > pq / 2 ? L(pq) : 0);
        }
        return c;
    }
    const auto z = multiply<r, true>(a, b);
    std::vector<L> c(len);
    for (int i = 0; i < len; ++i) {
        W lo = low(x[i], y[i]);
        U hi = high(lo, z[i]);
        // |答え| <= 2^63 << P Q R / 2 なので最上位桁だけで符号が分かる。
        c[i] = signed_value(lo + pq * (W(hi) - (hi > r / 2 ? r : 0)));
    }
    return c;
}

} // namespace convolution_detail

// 整数列の積。係数は [0, Mod) で返す。固定法の modint では法の明示も可能。
template<unsigned Mod = 998244353, class T,
         std::enable_if_t<std::is_integral_v<T>, int> = 0>
std::vector<T> convolution(const std::vector<T>& a, const std::vector<T>& b) {
    static_assert(1 <= Mod && Mod <= 2147483647);
    return convolution_detail::modular<Mod, true>(a, b, Mod);
}

template<class T, std::enable_if_t<std::is_integral_v<T>, int> = 0>
std::vector<T> convolution_mod(const std::vector<T>& a, const std::vector<T>& b, int mod) {
    if (mod < 1) throw std::invalid_argument("convolution_mod needs a positive modulus");
    if (mod == 998244353) return ::convolution(a, b);
    return convolution_detail::modular<0, true>(a, b, mod);
}

template<class Mint, std::enable_if_t<!std::is_integral_v<Mint>, int> = 0>
std::vector<Mint> convolution(const std::vector<Mint>& a, const std::vector<Mint>& b) {
    constexpr auto mod = convolution_detail::FixedMod<Mint>::value;
    if constexpr (mod) {
        return convolution_detail::modular<mod, true>(a, b, mod);
    } else {
        if (Mint::mod() == 998244353) return convolution_detail::modular<998244353, true>(a, b, 998244353);
        return convolution_detail::modular<0, true>(a, b, Mint::mod());
    }
}

template<unsigned Mod, class Mint,
         std::enable_if_t<!std::is_integral_v<Mint> && Mod != 0 && convolution_detail::FixedMod<Mint>::value == Mod, int> = 0>
std::vector<Mint> convolution(const std::vector<Mint>& a, const std::vector<Mint>& b) {
    return ::convolution<Mint>(a, b);
}

inline std::vector<long long> convolution_ll(const std::vector<long long>& a,
                                              const std::vector<long long>& b) {
    return convolution_detail::exact(a, b);
}

#endif // MATH_CONVOLUTION_HPP
