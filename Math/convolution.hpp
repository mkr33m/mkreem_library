#ifndef MATH_CONVOLUTION_HPP
#define MATH_CONVOLUTION_HPP

#include "detail/ntt.hpp"
#include <limits>
#include <memory>
#include <stdexcept>
#include <utility>
#if defined(__linux__) && !defined(CONVOLUTION_PORTABLE)
#include <sys/mman.h>
#endif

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

#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__)) && !defined(CONVOLUTION_PORTABLE)
// 負数には 2^31 以上の最小の P の倍数を足し、全域を符号なしで扱う。
template<U P, class T>
__attribute__((target("avx2")))
int normalize(const T* src, U* dst, int n) {
    constexpr U bias = ((W(1u << 31) + P - 1) / P) * P;
    constexpr U bound = std::is_signed_v<T> ? bias - 1 : ~U(0);
    int i = 0;
    for (; i + 8 <= n; i += 8) {
        __m256i x;
        std::memcpy(&x, src + i, sizeof(x));
        if constexpr (std::is_signed_v<T>) {
            auto mask = _mm256_srai_epi32(x, 31);
            x = _mm256_add_epi32(x, _mm256_and_si256(mask, _mm256_set1_epi32(bias)));
        }
        if constexpr (bound / P >= 16) x = Ntt<P>::scale(x, 1);
        else {
            if constexpr (bound / P >= 8) x = _mm256_min_epu32(x, _mm256_sub_epi32(x, _mm256_set1_epi32(8 * P)));
            if constexpr (bound / P >= 4) x = _mm256_min_epu32(x, _mm256_sub_epi32(x, _mm256_set1_epi32(4 * P)));
            if constexpr (bound / P >= 2) x = _mm256_min_epu32(x, _mm256_sub_epi32(x, _mm256_set1_epi32(2 * P)));
        }
        x = _mm256_min_epu32(x, _mm256_sub_epi32(x, _mm256_set1_epi32(P)));
        std::memcpy(dst + i, &x, sizeof(x));
    }
    return i;
}
#endif

// 入力は P で正規化済み、または各法へ変換する整数列。
template<U P, bool Simd, class T>
Vec multiply(const std::vector<T>& a, const std::vector<T>& b, std::unique_ptr<U[]>* work = nullptr) {
    using F = Ntt<P, generator(P), U, Simd>;
    if (a.size() < b.size()) return multiply<P, Simd>(b, a, work);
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
    auto load = [&](const std::vector<T>& src, U* dst) {
        int i = 0;
#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__)) && !defined(CONVOLUTION_PORTABLE)
        if constexpr (Simd && P < (1u << 30) && sizeof(T) == 4 && std::is_integral_v<T>) {
            if (__builtin_cpu_supports("avx2")) i = normalize<P>(src.data(), dst, int(src.size()));
        }
#endif
        std::transform(src.begin() + i, src.end(), dst + i, read);
    };
    Vec x;
    x.reserve(std::max(len, z));
    x.resize(z);
    const U *src_a = nullptr, *src_b = nullptr;
    if constexpr (std::is_same_v<T, U>) {
        // 入力を初段で直接読めるときは正規化とコピーを 1 回省く。
        if (n == z / 2 && F::can_fuse(z)) {
            src_a = a.data();
            if (n == m) src_b = b.data();
        }
    }
    if (!src_a) load(a, x.data());
    if (F::can_fuse(z)) {
        if (&a == &b) F::fused(x.data(), x.data(), z, n, n, src_a, src_a);
        else {
            // 右辺の作業領域は各素数で共用。初段が読まない上半分の零埋めは省ける。
            std::unique_ptr<U[]> local;
            auto& y = work ? *work : local;
            if (!y) y.reset(new U[z + 15]);  // 同じ入力対の各法では z が共通。
            // 右辺はキャッシュライン境界にそろえる。
            U* dst = y.get() + ((-reinterpret_cast<std::uintptr_t>(y.get()) & 63) / sizeof(U));
            if (!src_b) load(b, dst);
            std::fill(dst + m, dst + (m <= z / 2 ? z / 2 : z), 0);
            F::fused(x.data(), dst, z, n, m, src_a, src_b);
        }
    } else {
        F::template transform<false, true>(x);
        if (&a == &b) {
            for (U& v : x) v = W(v) * v % P;
        } else {
            Vec y(z);
            load(b, y.data());
            F::template transform<false, true>(y);
            for (int i = 0; i < z; ++i) x[i] = W(x[i]) * y[i] % P;
        }
        F::template transform<true, true>(x);
        const U inv = power(z, P - 2, P);
        for (int i = 0; i < std::min(z, len); ++i) x[i] = W(x[i]) * inv % P;
    }
    x.resize(len);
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

#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__)) && !defined(CONVOLUTION_PORTABLE)
// Garner 法で x + p b + pq c を復元。b は [0,q)、c は [0,r) の代表元を使う。
template<U Mod>
__attribute__((target("avx2")))
int combine(U* x, const U* y, const U* z, int n) {
    using V = __m256i;
    constexpr U ip = power(p, q - 2, q), ipq = power(pq % r, r - 2, r);
    constexpr U iq = power(q, r - 2, r);
    // p <= Mod < 2^30、p < 3r。Shoup 乗算は入力が 2^32 未満なら出力は法の 2 倍未満。
    const V Q = _mm256_set1_epi32(q), R = _mm256_set1_epi32(2 * r);
    const V M = _mm256_set1_epi32(Mod), M2 = _mm256_set1_epi32(2 * Mod);
    int i = 0;
    for (; i + 8 <= n; i += 8) {
        V a, b, c;
        std::memcpy(&a, x + i, sizeof(V));
        std::memcpy(&b, y + i, sizeof(V));
        std::memcpy(&c, z + i, sizeof(V));
        b = Ntt<q>::scale(_mm256_sub_epi32(_mm256_add_epi32(b, Q), a), ip);
        b = _mm256_min_epu32(b, _mm256_sub_epi32(b, Q));
        c = Ntt<r>::scale(_mm256_sub_epi32(_mm256_add_epi32(c, _mm256_set1_epi32(3 * r)), a), ipq);
        c = _mm256_sub_epi32(_mm256_add_epi32(c, R), Ntt<r>::scale(b, iq));
        c = _mm256_min_epu32(c, _mm256_sub_epi32(c, R));
        c = _mm256_min_epu32(c, _mm256_sub_epi32(c, _mm256_set1_epi32(r)));
        b = Ntt<Mod, 1>::scale(b, p % Mod);
        c = Ntt<Mod, 1>::scale(c, pq % Mod);
        V d = _mm256_add_epi32(b, c);
        d = _mm256_min_epu32(d, _mm256_sub_epi32(d, M2));
        d = _mm256_add_epi32(d, a);
        d = _mm256_min_epu32(d, _mm256_sub_epi32(d, M2));
        d = _mm256_min_epu32(d, _mm256_sub_epi32(d, M));
        std::memcpy(x + i, &d, sizeof(V));
    }
    return i;
}
#endif

template<U Mod>
inline constexpr U capacity = Mod > 2 && (Mod - 1) % 64 == 0 && prime(Mod)
        ? (Mod - 1) & (1u - Mod) : 0;

template<U Mod, bool Simd, class T>
std::vector<T> modular(const std::vector<T>& a, const std::vector<T>& b, U mod) {
    if (a.empty() || b.empty()) return {};
    if (a.size() < b.size()) return modular<Mod, Simd>(b, a, mod);
    constexpr U cap = capacity<Mod>;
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
        // 正規化済みの unsigned 列はそのまま使用。係数の上限を測って必要な素数を絞る。
        auto prepare = [&](const std::vector<T>& src, Vec& buf) -> std::pair<const Vec*, U> {
            U mx = 0;
            if constexpr (std::is_same_v<T, U>) {
                for (U t : src) mx = std::max(mx, t);
                if (mx < mod) return {&src, mx};
                mx = 0;
            }
            buf.resize(src.size());
            for (std::size_t i = 0; i < src.size(); ++i) {
                buf[i] = residue(src[i], mod);
                mx = std::max(mx, buf[i]);
            }
            return {&buf, mx};
        };
        Vec u, v;
        const auto [s, ma] = prepare(a, u);
        const auto [t, mb] = &a == &b ? std::make_pair(s, ma) : prepare(b, v);
        const W max_product = W(ma) * mb;
        if (!max_product) return std::vector<T>(len, make<T>(0));
        std::unique_ptr<U[]> work;
        x = multiply<p, Simd>(*s, *t, &work);
        if (max_product > (p - 1) / U(m)) y = multiply<q, Simd>(*s, *t, &work);
        if (max_product > (pq - 1) / U(m)) z = multiply<r, Simd>(*s, *t, &work);
    }
    const W factor = pq % mod;
    int i = 0;
#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__)) && !defined(CONVOLUTION_PORTABLE)
    if constexpr (Simd && Mod >= p && Mod < (1u << 30)) {
        if (!z.empty() && __builtin_cpu_supports("avx2"))
            i = combine<Mod>(x.data(), y.data(), z.data(), len);
    }
#endif
    for (; i < len; ++i) {
        W lo = y.empty() ? W(x[i]) : low(x[i], y[i]);
        if (!z.empty()) lo += factor * high(lo, z[i]);
        x[i] = lo % mod;
    }
    if constexpr (std::is_same_v<T, U>) return x;
    else if constexpr (std::is_integral_v<T>) return std::vector<T>(x.begin(), x.end());
    else {
        std::vector<T> c(len);
        for (int j = 0; j < len; ++j) c[j] = make<T>(x[j]);
        return c;
    }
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
    struct Bound {
        W mx = 0, sum = 0;
        bool positive = false, negative = false;
    };
    auto bound = [](const std::vector<L>& v) {
        Bound info;
        for (L x : v) {
            const W t = x < 0 ? -W(x) : W(x);
            info.mx = std::max(info.mx, t);
            info.sum = std::min(pq, info.sum + t);
            info.positive |= x > 0;
            info.negative |= x < 0;
        }
        return info;
    };
    const auto u = bound(a), v = &a == &b ? u : bound(b);
    if (!u.mx || !v.mx) return std::vector<L>(len);
    // 両列とも非零の項の符号が一定なら、積の符号が既知なので法の全域を使える。
    const bool known = !(u.positive && u.negative) && !(v.positive && v.negative);
    auto cutoff = [&](W mod) {
        if (!known) return mod / 2;
        return u.negative == v.negative ? mod - 1 : W(0);
    };
    auto fits = [&](W limit) {
        return u.sum <= limit / v.mx || v.sum <= limit / u.mx;
    };
    std::unique_ptr<U[]> work;
    const auto x = multiply<p, true>(a, b, &work);
    if (fits(known ? p - 1 : p / 2)) {
        work.reset();
        std::vector<L> c(len);
        const U cut = U(cutoff(p));
        for (int i = 0; i < len; ++i) c[i] = L(x[i]) - (x[i] > cut ? p : 0);
        return c;
    }
    const auto y = multiply<q, true>(a, b, &work);
    if (fits(known ? pq - 1 : pq / 2)) {
        work.reset();
        std::vector<L> c(len);
        const W cut = cutoff(pq);
        for (int i = 0; i < len; ++i) {
            W lo = low(x[i], y[i]);
            c[i] = L(lo) - (lo > cut ? L(pq) : 0);
        }
        return c;
    }
    const auto z = multiply<r, true>(a, b, &work);
    work.reset();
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

// 両方が移動可能で、前もって変換長分の容量があれば入力領域をそのまま使う。
template<unsigned Mod = 998244353>
std::vector<std::uint32_t> convolution(std::vector<std::uint32_t>&& a,
                                       std::vector<std::uint32_t>&& b) {
    static_assert(1 <= Mod && Mod <= 2147483647);
    constexpr unsigned cap = convolution_detail::capacity<Mod>;
    if constexpr (cap && Mod < (1u << 30)) {
        using F = convolution_detail::Ntt<Mod>;
        if (a.size() >= 64 && b.size() >= 64 && a.size() <= cap && b.size() <= cap) {
            const int n = int(a.size()), m = int(b.size()), len = n + m - 1;
            int z = 1;
            while (z < len) z *= 2;
            const std::int64_t extra = len - z / 2;
            // 偏りが大きい積と末尾の分離が有利な積は通常の判定に任せる。
            if (unsigned(z) <= cap && a.capacity() >= unsigned(z) && b.capacity() >= unsigned(z) &&
                std::min(n, m) > z / 16 && extra * extra > z &&
                F::can_fuse(z)) {
                a.resize(z);
                if (&a != &b) b.resize(z);
                F::fused(a.data(), b.data(), z, n, m, a.data(), b.data());
                a.resize(len);
                return std::move(a);
            }
        }
    }
    return ::convolution<Mod>(a, b);
}

// 係数を直接書き込んで使う。両入力を消費し、結果は左側の領域に残す。
template<unsigned Mod = 998244353>
class ConvolutionWorkspace {
    static_assert(1 <= Mod && Mod <= 2147483647);
    using U = std::uint32_t;
    static constexpr U cap = convolution_detail::capacity<Mod>;
    std::unique_ptr<U[]> storage;
    std::size_t allocated = 0, offset = 0, stride = 0;
    int n = 0, m = 0, z = 1;

public:
    struct View {
        U* ptr;
        std::size_t count;
        U* data() const { return ptr; }
        std::size_t size() const { return count; }
        U* begin() const { return ptr; }
        U* end() const { return ptr + count; }
        U& operator[](std::size_t i) const { return ptr[i]; }
    };

    ConvolutionWorkspace(std::size_t n, std::size_t m) { reset(n, m); }

    // 大きさを検査してから領域を確保する。入力の初期化は呼び出し側で行う。
    void reset(std::size_t left, std::size_t right) {
        constexpr U limit = std::max(1u << 24, cap);
        if (left > limit || right > limit || left + right > limit + 1)
            throw std::length_error("convolution result too long");
        const std::size_t len = left && right ? left + right - 1 : left + right;
        U size = 1;
        while (size < len) size *= 2;
        // 同じ添字が同じキャッシュセットに集中しないように右側をずらす。
        const std::size_t pitch = size + (size >= 4096 ? 384 : 16);
        const std::size_t words = pitch + size;
        if (!storage || allocated < words) {
            std::size_t alignment = 64;
#if defined(__linux__) && defined(MADV_HUGEPAGE) && !defined(CONVOLUTION_PORTABLE)
            if (size >= (1u << 18)) alignment = 1u << 21;
#endif
            storage.reset(new U[words + alignment / sizeof(U) - 1]);
            offset = (-reinterpret_cast<std::uintptr_t>(storage.get()) & (alignment - 1)) / sizeof(U);
            allocated = words;
#if defined(__linux__) && defined(MADV_HUGEPAGE) && !defined(CONVOLUTION_PORTABLE)
            // 自前の領域に完全に含まれるページだけを対象にする。失敗しても動作は変わらない。
            if (alignment > 64)
                ::madvise(storage.get() + offset, words * sizeof(U) / alignment * alignment, MADV_HUGEPAGE);
#endif
        }
        stride = pitch;
        n = int(left);
        m = int(right);
        z = int(size);
    }

    View a() { return {storage.get() + offset, std::size_t(n)}; }
    View b() { return {storage.get() + offset + stride, std::size_t(m)}; }
    View multiply() { return run<false>(); }
    // 両入力の全要素が [0, Mod) のときだけ使える。
    View multiply_reduced() { return run<true>(); }

private:
    template<bool Reduced>
    View run() {
        U* x = a().data();
        U* y = b().data();
        if (!n || !m) return {x, 0};
        const int len = n + m - 1;
        if constexpr (cap && Mod < (1u << 30)) {
            using F = convolution_detail::Ntt<Mod>;
            const std::int64_t extra = len - z / 2;
            if (U(z) <= cap && std::min(n, m) >= 64 && std::min(n, m) > z / 16 &&
                extra * extra > z && F::can_fuse(z)) {
                // 初段が参照する部分だけを零埋めする。
                std::fill(x + n, x + (n <= z / 2 ? z / 2 : z), 0u);
                std::fill(y + m, y + (m <= z / 2 ? z / 2 : z), 0u);
                if constexpr (Reduced) F::fused(x, y, z, n, m);
                else F::fused(x, y, z, n, m, x, y);
                return {x, std::size_t(len)};
            }
        }
        // 任意法、偏った長さ、非 AVX2 環境などは通常版と同じ判定に任せる。
        const auto c = ::convolution<Mod>(std::vector<U>(x, x + n), std::vector<U>(y, y + m));
        std::copy(c.begin(), c.end(), x);
        return {x, c.size()};
    }
};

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
