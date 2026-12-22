#ifndef math_HPP
#define math_HPP

#include "../Others/macros.hpp"
#include "kth_root_integer.hpp"
#include <cassert>
#include <cmath>
#include <cstdint>
#include <limits>
#include <type_traits>

namespace math {

    using ::kth_root_integer;
    using ::kth_root_integer_ceil;

    // e >= 0、かつ結果が ll に収まること。0^0 = 1。
    constexpr ll pow(ll n, ll e) {
        assert(e >= 0);
        // e >= 64 で結果が収まる底は 0, 1, -1 だけ。
        if (e >= 64) return (e & 1) ? n : n * n;
        ll result = (e & 1) ? n : 1;
        // 未使用の高い冪も計算するので、二乗は符号なしで行う。
        std::uint64_t p = n;
#if defined(__GNUC__) && __GNUC__ >= 8
#pragma GCC unroll 5
#endif
        for (int i = 1; i < 6; ++i) {
            p *= p;
            // i ビット目が立つときだけ p を選択し、それ以外は 1 を掛ける。
            const std::uint64_t mask = 0 - std::uint64_t((e >> i) & 1);
            result *= static_cast<ll>(1 + ((p - 1) & mask));
        }
        return result;
    }

    template <typename T>
    constexpr T floor(const T& x, const T& m) {
        assert(m > 0);
        return x / m - (x % m < 0);
    }

    template <typename T>
    constexpr T ceil(const T& x, const T& m) {
        assert(m > 0);
        return x / m + (x % m > 0);
    }

    template <typename T>
    T sqrt_floor(T n) {
        assert(n >= 0);
        if constexpr (std::numeric_limits<T>::is_integer && sizeof(T) <= 8) {
            return static_cast<T>(detail::sqrt_floor_u64(n));
#if defined(__SIZEOF_INT128__)
        } else if constexpr (std::is_same_v<T, __uint128_t> || std::is_same_v<T, __int128_t>) {
            const __uint128_t a = n;
            if (a <= UINT64_MAX) return detail::sqrt_floor_u64(a);
            // 近似値が 2^64 に丸められても uint64_t の範囲外に変換しない。
            const long double x = std::sqrt(static_cast<long double>(a));
            std::uint64_t r = x >= 0x1p64L ? UINT64_MAX : static_cast<std::uint64_t>(x);
            if constexpr (std::numeric_limits<long double>::digits < 64) {
                const auto next = (r + a / r) / 2;
                if (next <= UINT64_MAX) r = static_cast<std::uint64_t>(next);
            }
            while (__uint128_t(r) * r > a) --r;
            while (a - __uint128_t(r) * r > __uint128_t(2) * r) ++r;
            return r;
#endif
        } else {
            if (n < 2) return n;
            T r = static_cast<T>(std::sqrt(static_cast<long double>(n)));
            // その他の型でも r*r や (r+1)^2 のオーバーフローを避ける。
            while (r > n / r) --r;
            while (r + 1 <= n / (r + 1)) ++r;
            return r;
        }
    }

    template <typename T>
    T sqrt_ceil(T n) {
        const T r = sqrt_floor(n);
        return r + (r * r != n);
    }

    template <typename T>
    bool is_square(T n) {
        if (n < 0) return false;
        const T r = sqrt_floor(n);
        return r * r == n;
    }

    constexpr int log2_floor(ll n) {
        assert(n >= 0);
        return detail::log2_floor_u64(n);
    }

    // 符号付きへの暗黙変換で 2^63 以上を失わない。
    template <typename T, std::enable_if_t<std::is_unsigned_v<T> && sizeof(T) == 8, int> = 0>
    constexpr int log2_floor(T n) {
        return detail::log2_floor_u64(n);
    }

    constexpr int log2_ceil(std::uint64_t n) {
        return n == 0 ? -1 : detail::log2_floor_u64(n - 1) + 1;
    }

} // namespace math

#endif // math_HPP
