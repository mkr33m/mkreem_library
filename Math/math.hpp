#ifndef math_HPP
#define math_HPP

#include "../Others/macros.hpp"
#include "detail/inv_gcd.hpp"
#include <array>
#include <cassert>
#include <climits>
#include <cmath>
#include <cstdint>
#include <initializer_list>
#include <limits>
#include <numeric>
#include <optional>
#include <type_traits>
#include <utility>
#include <vector>

namespace math::detail {

    // 2 の冪を法とする場合は、最後に必要な下位ビットだけを取り出す。
    constexpr std::uint64_t power_low(std::uint64_t x, std::uint64_t n) {
        if (!(x & 1) && n >= 64) return 0;
        std::uint64_t r = 1;
        while (n) {
            r *= 1 + ((x - 1) & -(n & 1));
            x *= x;
            n >>= 1;
        }
        return r;
    }

    // 奇数 m の逆元を mod 2^64 で求める。初期値の下位 5 bit から毎回倍増。
    constexpr std::uint64_t inverse_odd(std::uint64_t m) {
        std::uint64_t x = (3 * m) ^ 2;
        for (int i = 0; i < 4; ++i) x *= 2 - m * x;
        return x;
    }

    template<bool Lazy>
    constexpr std::uint64_t power_odd(std::uint64_t x, std::uint64_t n,
                                      std::uint64_t m, std::uint64_t inv) {
        // R = 2^64。底だけに R を掛けておくと、累積値は常に通常の剰余で済む。
        const auto mul = [=](std::uint64_t a, std::uint64_t b) {
            const auto hi = std::uint64_t(__uint128_t(a) * b >> 64);
            const auto sub = std::uint64_t(__uint128_t(a * b * inv) * m >> 64);
            // ab < mR なので -m < hi - sub < m。4m <= R なら [0,2m) で次も乗算可能。
            if constexpr (Lazy) return hi + m - sub;
            else return hi - sub + (hi < sub ? m : 0);
        };
        auto base = std::uint64_t((__uint128_t(x) << 64) % m);
        std::uint64_t r = 1;
        while (n) {
            r ^= (r ^ mul(r, base)) & -(n & 1);
            base = mul(base, base);
            n >>= 1;
        }
        return r < m ? r : r - m;
    }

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
            static constexpr auto table = [] {
                constexpr int degree = K == 3 ? 4 : 3;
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
            if constexpr (K == 3) z += (t2 * t2) * p[4];
            x = table.scale[e] * z;
        }
        // Max 以下の候補だけを整数で累乗し、近似値の誤差を両方向に補正する。
        auto r = std::uint64_t(std::int64_t(x));
        while (r > Max || root_power<K>(r) > a) --r;
        while (r < Max && root_power<K>(r + 1) <= a) ++r;
        return r;
    }

    // x^k - 1 を UINT64_MAX で飽和させると、a = UINT64_MAX も含め比較 1 回で判定できる。
    template<int First, int Last, int Bits>
    inline constexpr auto root_powers = [] {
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

    template<bool Exact, int First, int Last, int Bits>
    inline auto small_root(std::uint64_t a, int k) {
        static_assert(First * Bits >= 64); // 答えは 2^Bits 未満
        // 答えは 2 以上。2 bit の場合は 3 に届くかの比較 1 回で済む。
        const auto& row = root_powers<First, Last, Bits>[k - First];
        int r = Bits == 2 ? 2 : 0;
#if defined(__GNUC__) && __GNUC__ >= 8
#pragma GCC unroll 8
#endif
        for (int i = Bits == 2 ? 0 : Bits - 1; i >= 0; --i) {
            r += (row[r + (1 << i)] < a) << i;
        }
        // x^k - 1 の表から完全冪かも判定できる。
        if constexpr (Exact) return row[r] == a - 1;
        else return std::uint64_t(r);
    }

    template<bool Exact>
    inline auto small_root(std::uint64_t a, int k) {
        if (k >= 32) return small_root<Exact, 32, 64, 2>(a, k);
        if (k >= 22) return small_root<Exact, 22, 32, 3>(a, k);
        if (k >= 16) return small_root<Exact, 16, 22, 4>(a, k);
        if (k >= 13) return small_root<Exact, 13, 16, 5>(a, k);
        if (k >= 11) return small_root<Exact, 11, 13, 6>(a, k);
        return small_root<Exact, 9, 11, 8>(a, k);
    }

} // namespace math::detail

namespace math {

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

    // m > 0。負の x が unsigned に変換される組み合わせだけ、広い符号付き型を使う。
    namespace detail {
        template<class X, class M>
        using DivType = std::conditional_t<
            std::numeric_limits<X>::is_signed && !std::numeric_limits<std::common_type_t<X, M>>::is_signed,
            std::conditional_t<(sizeof(M) < sizeof(ll)), ll, __int128_t>, std::common_type_t<X, M>>;
    }

    // 先頭を非型引数にし、floor<T> / ceil<T> と型を明示した呼び出しは従来の関数に限定する。
    template<int = 0, class X, class M, std::enable_if_t<!std::is_same_v<X, M>, int> = 0>
    constexpr auto floor(X x, M m) {
        using T = detail::DivType<X, M>;
        assert(m > 0);
        return math::floor(T(x), T(m));
    }

    template<int = 0, class X, class M, std::enable_if_t<!std::is_same_v<X, M>, int> = 0>
    constexpr auto ceil(X x, M m) {
        using T = detail::DivType<X, M>;
        assert(m > 0);
        return math::ceil(T(x), T(m));
    }

    template<class X, class M>
    constexpr auto mod(X x, M m) {
        using T = detail::DivType<X, M>;
        assert(m > 0);
        const T r = T(x) % T(m);
        return T(r < 0 ? r + T(m) : r);
    }

    template<class X, class M>
    constexpr auto divmod(X x, M m) {
        using T = detail::DivType<X, M>;
        assert(m > 0);
        const T q = T(x) / T(m), r = T(x) % T(m);
        return std::pair<T, T>{T(q - (r < 0)), T(r < 0 ? r + T(m) : r)};
    }

    // n >= 0, m >= 1。0^0 = 1 としてから剰余を取る。
    constexpr ll pow_mod(ll x, ll n, int m) {
        assert(n >= 0 && m > 0);
        if (m == 1 || !n) return m != 1;
        if (!(m & (m - 1))) return detail::power_low(x, n) & (m - 1);
        std::uint32_t base = detail::residue(x, m);
        if (base <= 1 || n == 1) return base;
        const std::uint32_t mod = m;
        const std::uint64_t inv = UINT64_MAX / mod;
        // 遅延 Barrett 還元。積 z < 4m^2 < 2^64 より推定商の不足は高々 1。
        // 毎回の補正を省き、最後の 1 回だけ [0,2m) から [0,m) に戻す。
        const auto mul = [=](std::uint32_t a, std::uint32_t b) {
            const std::uint64_t z = std::uint64_t(a) * b;
            return std::uint32_t(z) - std::uint32_t(__uint128_t(z) * inv >> 64) * mod;
        };
        std::uint32_t r = 1;
        do {
            r = mul(r, (n & 1) ? base : 1u);
            base = mul(base, base);
            n >>= 1;
        } while (n);
        return r < mod ? r : r - mod;
    }

    // int を超える法にも対応。偶数なら 2 の冪と奇数部に分けて最後に合成する。
    template<class M, std::enable_if_t<std::is_integral_v<M> && !std::is_same_v<M, int>, int> = 0>
    constexpr ll pow_mod(ll x, ll n, M m) {
        assert(n >= 0 && m > 0 && std::uint64_t(m) <= LLONG_MAX);
        if (m <= INT_MAX) return pow_mod(x, n, int(m));
        if (!n) return 1;
        const std::uint64_t two = std::uint64_t(m) & -std::uint64_t(m);
        if (two == std::uint64_t(m)) return detail::power_low(x, n) & (two - 1);
        const std::uint64_t base = detail::residue(x, m);
        if (base <= 1 || n == 1) return base;
        const std::uint64_t odd = std::uint64_t(m) >> detail::log2_floor_u64(two);
        const auto inv = detail::inverse_odd(odd);
        const auto r = odd < (1ULL << 62) ? detail::power_odd<true>(base, n, odd, inv)
                                          : detail::power_odd<false>(base, n, odd, inv);
        if (two == 1) return r;
        const auto low = detail::power_low(base, n);
        return r + odd * (((low - r) * inv) & (two - 1));
    }

    constexpr std::optional<ll> try_inv_mod(ll x, ll m) {
        const auto [g, inv] = detail::inv_gcd(detail::residue(x, m), m);
        if (g != 1) return std::nullopt;
        return inv;
    }

    // m >= 1 かつ gcd(x, m) = 1。法が 1 のときも 0 を返す。
    constexpr ll inv_mod(ll x, ll m) {
        const auto [g, inv] = detail::inv_gcd(detail::residue(x, m), m);
        assert(g == 1);
        return inv;
    }

    // 戻り値の型に倍数が収まること。
    template<class X, class M>
    constexpr auto floor_multiple(X x, M m) {
        using T = detail::DivType<X, M>;
        const T r = math::mod(x, m);
        assert(T(x) >= std::numeric_limits<T>::lowest() + r);
        return T(T(x) - r);
    }

    template<class X, class M>
    constexpr auto ceil_multiple(X x, M m) {
        using T = detail::DivType<X, M>;
        const T r = math::mod(x, m);
        const T d = r ? T(m) - r : 0;
        assert(T(x) <= std::numeric_limits<T>::max() - d);
        return T(T(x) + d);
    }

    // 最も近い整数。ちょうど半分なら 0 から遠い方に丸める。
    template<class X, class M>
    constexpr auto round_div(X x, M m) {
        using T = detail::DivType<X, M>;
        assert(m > 0);
        const T q = T(x) / T(m), r = T(x) % T(m);
        const T d = r < 0 ? -r : r;
        return T(d < T(m) - d ? q : (r < 0 ? q - 1 : q + 1));
    }

    // 非負整数の上限付き演算。途中の値が 64 bit に収まらなくてもよい。
    constexpr std::uint64_t add_cap(std::uint64_t a, std::uint64_t b, std::uint64_t lim) {
        const auto s = a + b;
        return s < a || s > lim ? lim : s;
    }

    constexpr std::uint64_t mul_cap(std::uint64_t a, std::uint64_t b, std::uint64_t lim) {
        const auto p = __uint128_t(a) * b;
        return p > lim ? lim : std::uint64_t(p);
    }

    constexpr std::uint64_t pow_cap(std::uint64_t a, std::uint64_t e, std::uint64_t lim) {
        if (!e) return lim != 0;
        if (!a || !lim) return 0;
        if (a == 1) return 1;
        if (a >= lim || e >= 64) return lim;
        std::uint64_t result = 1;
        for (;;) {
            if (e & 1) {
                result = mul_cap(result, a, lim);
                if (result == lim) return lim;
            }
            e >>= 1;
            if (!e) return result;
            a = mul_cap(a, a, lim);
            if (a == lim) return lim;
        }
    }

    constexpr std::uint64_t lcm_cap(std::uint64_t a, std::uint64_t b, std::uint64_t lim) {
        if (!a || !b) return 0;
        if (a >= lim || b >= lim) return lim;
        return mul_cap(a / std::gcd(a, b), b, lim);
    }

    // c > 0、丸めた商が uint64_t に収まること。小さい積は 64 bit の除算で済む。
    constexpr std::uint64_t mul_div_floor(std::uint64_t a, std::uint64_t b, std::uint64_t c) {
        const auto p = __uint128_t(a) * b;
        assert((p >> 64) < c);
        return p <= UINT64_MAX ? std::uint64_t(p) / c : std::uint64_t(p / c);
    }

    constexpr std::uint64_t mul_div_ceil(std::uint64_t a, std::uint64_t b, std::uint64_t c) {
        const auto p = __uint128_t(a) * b + (c - 1);
        assert((p >> 64) < c);
        return p <= UINT64_MAX ? std::uint64_t(p) / c : std::uint64_t(p / c);
    }

    // 総和は ll に収まること。区間は [l, r)。
    namespace detail {
        constexpr ll sum_result(__int128_t s) {
            assert(LLONG_MIN <= s && s <= LLONG_MAX);
            return ll(s);
        }
    }

    constexpr ll triangular(ll n) {
        assert(n >= 0);
        return detail::sum_result(__int128_t(n) * (__int128_t(n) + 1) / 2);
    }

    constexpr ll range_sum(ll l, ll r) {
        assert(l <= r);
        return detail::sum_result((__int128_t(r) - l) * (__int128_t(l) + r - 1) / 2);
    }

    constexpr ll arith_sum(ll a, ll d, ll n) {
        assert(n >= 0);
        const auto ends = 2 * __int128_t(a) + (__int128_t(n) - 1) * d;
        assert(!n || (2 * __int128_t(LLONG_MIN) <= ends && ends <= 2 * __int128_t(LLONG_MAX)));
        return detail::sum_result(ends * n / 2);
    }

    constexpr ll square_sum(ll n) {
        assert(0 <= n && n <= 3024616); // 総和が ll に収まる最大の n
        return detail::sum_result(__int128_t(n) * (n + 1) * (2 * n + 1) / 6);
    }

    constexpr std::uint64_t count_multiples(ll l, ll r, ll m) {
        assert(l <= r && m > 0);
        return std::uint64_t(math::ceil(r, m)) - std::uint64_t(math::ceil(l, m));
    }

    // 長さ m の区間ごとに 1 個。末尾の余りに該当する点があるかを調べる。
    // a - l は負なら補数を使う。(-x-1) mod m = m-1-(x mod m) より 64 bit 除算で済む。
    constexpr std::uint64_t count_congruent(ll l, ll r, ll m, ll a = 0) {
        assert(l <= r && m > 0);
        using U = std::uint64_t;
        const U len = U(r) - U(l), delta = U(a) - U(l);
        const U mask = U(0) - U(a < l);
        const U d = (delta ^ mask) % U(m);
        const U offset = (d ^ mask) + (U(m) & mask); // a < l なら m-1-d、他は d
        return len / U(m) + (offset < len % U(m));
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

    // x^k <= a を満たす最大の非負整数 x。k >= 1。
    inline std::uint64_t kth_root_integer(std::uint64_t a, int k) {
        assert(k >= 1);
        if (k == 1) return a;
        if (k == 2) return detail::sqrt_floor_u64(a);
        if (k >= 64 || (a >> k) == 0) return a != 0;
        if (k >= 9) return detail::small_root<false>(a, k);
        if (k == 8) return detail::fixed_root<8, 255>(a);
        if (k == 7) return detail::fixed_root<7, 565>(a);
        if (k == 6) return detail::fixed_root<6, 1625>(a);
        if (k == 5) return detail::fixed_root<5, 7131>(a);
        if (k == 4) return detail::fixed_root<4, 65535>(a);
        return detail::fixed_root<3, 2642245>(a);
    }

    // x^k >= a を満たす最小の非負整数 x。k >= 1。
    inline std::uint64_t kth_root_integer_ceil(std::uint64_t a, int k) {
        assert(k >= 1);
        return a ? kth_root_integer(a - 1, k) + 1 : 0;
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

    // 0 のとき msb と lsb は -1、bit_width と lowbit は 0。
    constexpr int bit_width(std::uint64_t n) {
        return n ? detail::log2_floor_u64(n) + 1 : 0;
    }

    constexpr int msb(std::uint64_t n) {
        return detail::log2_floor_u64(n);
    }

    constexpr std::uint64_t lowbit(std::uint64_t n) {
        return n & -n;
    }

    constexpr int lsb(std::uint64_t n) {
#if defined(__GNUC__) || defined(__clang__)
        return n ? __builtin_ctzll(n) : -1;
#else
        return msb(lowbit(n));
#endif
    }

    constexpr bool is_pow2(std::uint64_t n) {
        return n && !(n & (n - 1));
    }

    constexpr std::uint64_t pow2_floor(std::uint64_t n) {
        return n ? std::uint64_t(1) << msb(n) : 0;
    }

    // 0, 1 は 1 に切り上げる。2^64 は 0 で表す。
    constexpr std::uint64_t pow2_ceil(std::uint64_t n) {
        return n <= 1 ? 1 : pow2_floor(n - 1) << 1;
    }

    template<class T>
    constexpr int sgn(const T& x) {
        return (0 < x) - (x < 0);
    }

    // 入力は 64 bit 以下の整数。符号が異なる型を混ぜる場合も差は uint64_t に収まること。
    template<class A, class B>
    constexpr std::uint64_t abs_diff(A a, B b) {
        static_assert(sizeof(A) <= 8 && sizeof(B) <= 8);
        if constexpr (std::numeric_limits<A>::is_signed == std::numeric_limits<B>::is_signed) {
            const auto d = std::uint64_t(a) - std::uint64_t(b);
            return a < b ? -d : d;
        }
        const auto d = __int128_t(a) - __int128_t(b);
        const auto mag = d < 0 ? -d : d;
        assert(mag <= UINT64_MAX);
        return std::uint64_t(mag);
    }

    // 負の数でも k が奇数なら絶対値を調べる。
    template<class T>
    inline bool is_kth_power(T n, int k) {
        assert(k >= 1);
        if (n < 0 && !(k & 1)) return false;
        const auto a = abs_diff(n, T(0));
        if (a <= 1 || k == 1) return true;
        if (k == 2) return is_square(a);
        if (k >= 64 || (a >> k) == 0) return false;
        if (k == 3) {
            // 立方数の 63 を法とする剰余は 9 種類。
            constexpr auto residues = [] {
                std::uint64_t mask = 0;
                for (int i = 0; i < 63; ++i) mask |= std::uint64_t(1) << (i * i * i % 63);
                return mask;
            }();
            if (!((residues >> (a % 63)) & 1)) return false;
            const auto x = kth_root_integer(a, 3);
            return x * x * x == a;
        }
        if (k >= 9) return detail::small_root<true>(a, k);
        const auto x = kth_root_integer(a, k);
        // 切り捨て根なので x^k は a 以下。
        if (k == 4) return detail::root_power<4>(x) == a;
        if (k == 5) return detail::root_power<5>(x) == a;
        if (k == 6) return detail::root_power<6>(x) == a;
        if (k == 7) return detail::root_power<7>(x) == a;
        return detail::root_power<8>(x) == a;
    }

    template<class T>
    inline bool is_cube(T n) {
        return is_kth_power(n, 3);
    }

    template<class Range>
    constexpr std::uint64_t gcd_all(const Range& v) {
        std::uint64_t g = 0;
        for (auto x : v) {
            g = std::gcd(g, abs_diff(x, decltype(x)(0)));
            if (g == 1) break;
        }
        return g;
    }

    // 最終結果が uint64_t に収まること。途中であふれても後続の 0 を優先する。
    template<class Range>
    constexpr std::uint64_t lcm_all(const Range& v) {
        std::uint64_t l = 1;
        for (auto x : v) {
            const auto a = abs_diff(x, decltype(x)(0));
            if (!a) return 0;
            const auto p = __uint128_t(l / std::gcd(l, a)) * a;
            // 0 はオーバーフローの印。後から 0 が来ればその時点で正解が確定する。
            l = p > UINT64_MAX ? 0 : std::uint64_t(p);
        }
        assert(l);
        return l;
    }

    template<class T = ll>
    constexpr std::uint64_t gcd_all(std::initializer_list<T> v) {
        return gcd_all<std::initializer_list<T>>(v);
    }

    template<class T = ll>
    constexpr std::uint64_t lcm_all(std::initializer_list<T> v) {
        return lcm_all<std::initializer_list<T>>(v);
    }

    // xor_prefix は 0 から n まで両端を含む。xor_range は [l, r)。
    constexpr std::uint64_t xor_prefix(std::uint64_t n) {
        return ((n & 1) ? 0 : n) ^ (((n + 1) >> 1) & 1);
    }

    constexpr std::uint64_t xor_range(std::uint64_t l, std::uint64_t r) {
        assert(l <= r);
        return xor_prefix(r - 1) ^ xor_prefix(l - 1);
    }

} // namespace math

namespace math::detail {

    inline constexpr auto decimal_powers = [] {
        std::array<std::uint64_t, 20> p{1};
        for (int i = 1; i < 20; ++i) p[i] = p[i - 1] * 10;
        return p;
    }();

    inline constexpr auto decimal_pair_sum = [] {
        std::array<unsigned char, 100> sums{};
        for (int i = 0; i < 100; ++i) sums[i] = i / 10 + i % 10;
        return sums;
    }();

    inline constexpr auto decimal_pair_reverse = [] {
        std::array<unsigned char, 100> rev{};
        for (int i = 0; i < 100; ++i) rev[i] = i % 10 * 10 + i / 10;
        return rev;
    }();

    // 下位桁から順に渡す。2 の冪ではシフトを使い、その他の基数では 2 桁ずつ取り出す。
    template<class F>
    constexpr void visit_digits(std::uint64_t n, int base, F emit) {
        if ((base & (base - 1)) == 0) {
            int shift = log2_floor_u64(base);
            do {
                emit(n & (base - 1));
                n >>= shift;
            } while (n);
        } else {
            const std::uint64_t pair_base = std::uint64_t(base) * base;
            while (n >= pair_base) {
                auto x = n % pair_base;
                emit(x % base);
                emit(x / base);
                n /= pair_base;
            }
            emit(n % base);
            if (n >= unsigned(base)) emit(n / base);
        }
    }

    constexpr std::uint64_t append_digit(std::uint64_t n, std::uint64_t d, int base) {
        assert(__uint128_t(n) * base + d <= UINT64_MAX);
        return n * base + d;
    }

} // namespace math::detail

namespace math {

    constexpr int digit_count(std::uint64_t n, int base = 10) {
        assert(base >= 2);
        if (base == 10) {
            // 最下位ビットを立てても 10 の正の冪をまたがない。0 も 1 桁として扱える。
            n |= 1;
            // 1 <= w <= 64 で floor(w log10(2)) と一致。10^e を境に 1 桁補正する。
            int e = ((detail::log2_floor_u64(n) + 1) * 1233) >> 12;
            return e + (n >= detail::decimal_powers[e]);
        }
        if (n < unsigned(base)) return 1;
        if ((base & (base - 1)) == 0)
            return 1 + detail::log2_floor_u64(n) / detail::log2_floor_u64(base);
        const std::uint64_t pair_base = std::uint64_t(base) * base;
        int count = 1;
        for (; n >= pair_base; n /= pair_base) count += 2;
        return count + (n >= unsigned(base));
    }

    constexpr std::uint64_t digit_sum(std::uint64_t n, int base = 10) {
        assert(base >= 2);
#if defined(__GNUC__) || defined(__clang__)
        if (base == 2) return __builtin_popcountll(n);
#endif
        std::uint64_t sum = 0;
        if (base == 10) {
            do {
                unsigned x = n % 10000;
                sum += detail::decimal_pair_sum[x % 100] + detail::decimal_pair_sum[x / 100];
                n /= 10000;
            } while (n);
        } else {
            detail::visit_digits(n, base, [&](int d) { sum += d; });
        }
        return sum;
    }

    // 最上位桁が先頭。0 は {0}。
    inline std::vector<int> digits(std::uint64_t n, int base = 10) {
        assert(base >= 2);
        int buf[64];
        int* p = buf + 64;
        detail::visit_digits(n, base, [&](int d) { *--p = d; });
        return {p, buf + 64};
    }

    // 空列は 0。from_digits, reverse_digits は結果が uint64_t に収まること。
    template<class Range>
    constexpr std::uint64_t from_digits(const Range& v, int base = 10) {
        assert(base >= 2);
        std::uint64_t n = 0;
        for (auto d : v) {
            assert(__uint128_t(d) < unsigned(base));
            n = detail::append_digit(n, d, base);
        }
        return n;
    }

    constexpr std::uint64_t from_digits(std::initializer_list<int> v, int base = 10) {
        return from_digits<decltype(v)>(v, base);
    }

    constexpr std::uint64_t reverse_digits(std::uint64_t n, int base = 10) {
        assert(base >= 2);
#if defined(__GNUC__) || defined(__clang__)
        if (base == 2 && n) {
            // 各バイト内のビット列を反転し、バイト順を反転して余分な 0 を除く。
            const int shift = 63 - detail::log2_floor_u64(n);
            constexpr std::uint64_t a = 0x5555555555555555ULL, b = 0x3333333333333333ULL;
            constexpr std::uint64_t c = 0x0f0f0f0f0f0f0f0fULL;
            n = ((n & a) << 1) | ((n >> 1) & a);
            n = ((n & b) << 2) | ((n >> 2) & b);
            n = ((n & c) << 4) | ((n >> 4) & c);
            return __builtin_bswap64(n) >> shift;
        }
#endif
        std::uint64_t rev = 0;
        if (base == 10) {
            while (n >= 10000) {
                unsigned x = n % 10000;
                rev = rev * 10000 + detail::decimal_pair_reverse[x % 100] * 100
                                  + detail::decimal_pair_reverse[x / 100];
                n /= 10000;
            }
            if (n >= 100) {
                rev = rev * 100 + detail::decimal_pair_reverse[n % 100];
                n /= 100;
            }
            return n < 10 ? detail::append_digit(rev, n, 10)
                          : detail::append_digit(rev, detail::decimal_pair_reverse[n], 100);
        }
        detail::visit_digits(n, base, [&](int d) { rev = detail::append_digit(rev, d, base); });
        return rev;
    }

    // 下半分だけ反転するので、全桁を反転した結果が uint64_t に収まらなくてもよい。
    constexpr bool is_palindrome(std::uint64_t n, int base = 10) {
        assert(base >= 2);
        if (base == 2) return n == reverse_digits(n, 2);
        if (base == 10) {
            // 先頭桁と末尾桁が異なるものを先に除外する。
            auto p = detail::decimal_powers[digit_count(n) - 1];
            if (n % 10 != n / p) return false;
        } else if (n % base == 0) return n == 0;
        std::uint64_t rev = 0;
        while (n > rev) {
            auto q = n / base;
            if (q == rev) return true;
            rev = rev * base + n % base;
            n = q;
        }
        return n == rev;
    }

} // namespace math

// 従来のグローバル名でも同じ関数を使えるようにする。
using math::kth_root_integer;
using math::kth_root_integer_ceil;

#endif // math_HPP
