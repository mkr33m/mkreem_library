#ifndef kth_root_integer_HPP
#define kth_root_integer_HPP

#include <array>
#include <cassert>
#include <cmath>
#include <cstdint>

namespace math {
namespace detail {

constexpr int log2_floor_u64(std::uint64_t n) {
    if (!n) return -1;
#if defined(__GNUC__) || defined(__clang__)
    return 63 - __builtin_clzll(n);
#else
    int r = 0;
    for (int i = 32; i; i /= 2) {
        if (n >> i) {
            n >>= i;
            r += i;
        }
    }
    return r;
#endif
}

inline std::uint64_t sqrt_floor_u64(std::uint64_t a) {
    // 上位 63 bit なら符号付き整数と同じ命令で double に変換できる。
    // 最下位 bit の除去と平方根の丸めによるずれは高々 1。
    const auto r = std::uint64_t(std::int64_t(std::sqrt(double(a >> 1) * 2)));
    // 差の最上位 bit が立てば r は 1 大きく、そうでなく差が 2r を超えれば 1 小さい。
    // 符号なしで差を取るので、r = 2^32 に丸められたときも同じ式が使える。
    const auto d = a - r * r;
    return r + (d > 2 * r) - 2 * (d >> 63);
}

template<int K, class T>
constexpr T root_power(T x) {
    if constexpr (K == 1) return x;
    else {
        auto y = root_power<K / 2>(x);
        return y * y * (K % 2 ? x : 1);
    }
}

template<int K, int Max>
inline std::uint64_t fixed_root(std::uint64_t a) {
    // Max^K <= UINT64_MAX < (Max + 1)^K。最後の乗算だけは比較に置き換える。
    static_assert(root_power<K - 1>(std::uint64_t(Max)) <= UINT64_MAX / Max);
    static_assert(root_power<K - 1>(std::uint64_t(Max + 1)) > UINT64_MAX / (Max + 1));

    double x;
    if constexpr (K == 4 || K == 8) {
        x = std::sqrt(std::sqrt(double(a >> 1) * 2));
        if constexpr (K == 8) x = std::sqrt(x);
    } else {
        // a = 2^e (m + t) / 16、m = 16.5, 17.5, ..., 31.5、-0.5 <= t < 0.5。
        // 2^(e/K) と ((m+t)/16)^(1/K) の t = 0 での Taylor 係数を前計算する。
        // Newton 法はコンパイル時だけ使い、実行時は乗算と加減算で近似する。
        constexpr int degree = K == 3 ? 4 : 3;
        static constexpr auto table = [] {
            auto estimate = [](double n, double y) {
                for (int j = 0; j < 9; ++j) y += (n / root_power<K - 1>(y) - y) / K;
                return y;
            };
            struct Table {
                double scale[64], coeff[16][degree + 1];
            } t{};
            for (int i = 0; i < 64; ++i)
                t.scale[i] = estimate(double(std::uint64_t(1) << i), double(1 << (i / K + 1)));
            for (int i = 0; i < 16; ++i) {
                double m = 16.5 + i;
                auto& p = t.coeff[i];
                p[0] = estimate(m / 16, 2);
                for (int j = 1; j <= degree; ++j) p[j] = p[j - 1] * (1.0 / K - j + 1) / (m * j);
            }
            return t;
        }();
        int e = log2_floor_u64(a);
        auto norm = a << (63 - e);
        const auto& p = table.coeff[(norm >> 59) - 16];
        double t = double(norm & ((1ULL << 59) - 1)) * 0x1p-59 - 0.5;
        double t2 = t * t;
        double z = (p[0] + p[1] * t) + t2 * (p[2] + p[3] * t);
        if constexpr (degree == 4) z += (t2 * t2) * p[4];
        x = table.scale[e] * z;
    }
    // Max 以下の候補だけを整数で累乗し、近似値の誤差を両方向に補正する。
    auto r = std::uint64_t(std::int64_t(x));
    while (r > Max || root_power<K>(r) > a) --r;
    while (r < Max && root_power<K>(r + 1) <= a) ++r;
    return r;
}

template<int First, int Last, int Bits>
inline std::uint64_t small_root(std::uint64_t a, int k) {
    static_assert(First * Bits >= 64); // 答えは 2^Bits 未満
    // x^k - 1 を UINT64_MAX で飽和させると、a = UINT64_MAX も含め比較 1 回で判定できる。
    static constexpr auto power = [] {
        std::array<std::array<std::uint64_t, 1 << Bits>, Last - First> p{};
        for (int x = 1; x < (1 << Bits); ++x) {
            std::uint64_t v = 1;
            for (int e = 1; e < Last; ++e) {
                v = v <= UINT64_MAX / x ? v * x : 0;
                if (e >= First) p[e - First][x] = v - 1;
            }
        }
        return p;
    }();
    // 呼び出し時点で答えは 2 以上。
    if constexpr (Bits == 2) return 2 + (power[k - First][3] < a);
    int r = 0;
#if defined(__GNUC__) && __GNUC__ >= 8
#pragma GCC unroll 8
#endif
    for (int i = Bits - 1; i >= 0; --i) {
        r += (power[k - First][r + (1 << i)] < a) << i;
    }
    return r;
}

} // namespace detail
} // namespace math

// x^k <= a を満たす最大の非負整数 x。k >= 1。
inline std::uint64_t kth_root_integer(std::uint64_t a, int k) {
    assert(k >= 1);
    if (k == 1) return a;
    if (k == 2) return math::detail::sqrt_floor_u64(a);
    if (k >= 64 || (a >> k) == 0) return a != 0;
    if (k >= 32) return math::detail::small_root<32, 64, 2>(a, k);
    if (k >= 22) return math::detail::small_root<22, 32, 3>(a, k);
    if (k >= 16) return math::detail::small_root<16, 22, 4>(a, k);
    if (k >= 13) return math::detail::small_root<13, 16, 5>(a, k);
    if (k >= 11) return math::detail::small_root<11, 13, 6>(a, k);
    if (k >= 9) return math::detail::small_root<9, 11, 8>(a, k);
    if (k == 8) return math::detail::fixed_root<8, 255>(a);
    if (k == 7) return math::detail::fixed_root<7, 565>(a);
    if (k == 6) return math::detail::fixed_root<6, 1625>(a);
    if (k == 5) return math::detail::fixed_root<5, 7131>(a);
    if (k == 4) return math::detail::fixed_root<4, 65535>(a);
    return math::detail::fixed_root<3, 2642245>(a);
}

// x^k >= a を満たす最小の非負整数 x。k >= 1。
inline std::uint64_t kth_root_integer_ceil(std::uint64_t a, int k) {
    assert(k >= 1);
    return a ? kth_root_integer(a - 1, k) + 1 : 0;
}

#endif // kth_root_integer_HPP
