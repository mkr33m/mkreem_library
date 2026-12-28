#ifndef floor_sum_HPP
#define floor_sum_HPP

#include <array>
#include <cassert>
#include <cstdint>

namespace math::detail {

    // H(n) = 2F(n) - q(n-1) + n。m が小さくなったら、残りを周期 m で一括計算する。
    // q = floor((an+b)/m)、r = (an+b) mod m とすると
    // H(n+m) - H(n) = r + 2F(m) - a(m-1) + m-b。r は周期ごとに同じ。
    inline constexpr int floor_table_limit = 12;
    inline constexpr auto floor_table = [] {
        constexpr int side = floor_table_limit * (floor_table_limit + 1) / 2;
        std::array<std::uint16_t, side * side> table{};
        int pos = 0;
        for (int m = 1; m <= floor_table_limit; ++m) {
            for (int a = 0; a < m; ++a) for (int b = 0; b < m; ++b) {
                int f = 0;
                for (int d = 0; d < m; ++d) {
                    const int q = (a * d + b) / m;
                    const int h = 2 * f - q * (d - 1) + d;
                    assert(0 <= h && h < 256);
                    table[pos++] = h;
                    f += q;
                }
                const int step = 2 * f - a * (m - 1) + m - b;
                assert(0 <= step && step < 256);
                for (int d = 0; d < m; ++d) table[pos - m + d] |= step << 8;
            }
        }
        return table;
    }();

    // 0 <= a, b < m。両端 i = 0, n の余り b, r を持ち、反復内の除算を
    // 互いに独立な 32 bit の 3 組にする。2 * F <= n * (n - 1) < 2^64。
    constexpr std::uint64_t floor_sum_reduced(std::uint32_t n, std::uint32_t m,
                                              std::uint32_t a, std::uint32_t b) {
        using U = std::uint32_t;
        using W = std::uint64_t;
        const W y = W(a) * n + b;
        if (y < m) return 0;
        U q = y / m, r = y % m;
        W twice = W(q) * (n - 1) - n;
        do {
            if (m <= floor_table_limit) {
                // 法が m 未満のブロックは合計 1^3 + ... + (m-1)^3 個。
                const U side = (m - 1) * m / 2;
                const U entry = floor_table[side * side + (a * m + b) * m + n % m];
                return (twice + (entry & 255) + W(n / m) * (r + (entry >> 8))) / 2;
            }
            const U k = m / a, u = m % a;
            const U t = r / a, right = r % a;
            const U v = b / a, left = b % a;

            // 床和 F を転置すると F(q, a, m, r) = kq(q-1)/2 + tq + F(q, a, u, right)。
            // H = 2F - q(n-1) + n と置くと H - H' = (q-1)v + (q+1)t。
            // u > a/2 なら内部の添字 1..q-1 を反転しても H は同じ。
            twice += (W(q) - 1) * v + (W(q) + 1) * t;
            const U next = n - k * q + v - t;
            const U mask = 0u - (u > a - u);
            const U flip = (left ^ right) & mask;
            // 反転時は次の商が q - next、両端の余りも入れ替わる。
            n = q;
            q = (next ^ mask) + ((q + 1) & mask);
            m = a;
            a = u > a - u ? a - u : u;
            b = right ^ flip;
            r = left ^ flip;
        } while (q);
        // 終端では F = 0, H = n。下位 64 bit に復元した 2F を割る。
        return (twice + n) / 2;
    }

    template<class T>
    constexpr T floor_sum_impl(long long n, long long m, long long a, long long b) {
        using W = std::uint64_t;
        assert(0 <= n && n <= UINT32_MAX && 1 <= m && m <= UINT32_MAX);
        T sum = 0;
        if (W(a) >= W(m)) {
            const long long r = a % m;
            sum += T(a / m - (r < 0)) * (W(n) * (n - 1) / 2);
            a = r < 0 ? r + m : r;
        }
        if (W(b) >= W(m)) {
            const long long r = b % m;
            sum += T(b / m - (r < 0)) * n;
            b = r < 0 ? r + m : r;
        }
        return sum + floor_sum_reduced(n, m, a, b);
    }

} // namespace math::detail

namespace math {

    // 0 <= i < n の floor((a*i+b)/m) の総和。ACL と同じく下位 64 bit を返す。
    constexpr long long floor_sum(long long n, long long m, long long a, long long b) {
        return static_cast<long long>(detail::floor_sum_impl<std::uint64_t>(n, m, a, b));
    }

    // 同じ入力範囲で総和を正確に返す。
    constexpr __int128_t floor_sum_128(long long n, long long m, long long a, long long b) {
        return detail::floor_sum_impl<__int128_t>(n, m, a, b);
    }

    // 各項を [0, m) に正規化した余りの総和。答えは n * (m - 1) 以下なので下位 64 bit で十分。
    constexpr unsigned long long mod_sum(long long n, long long m, long long a, long long b) {
        const auto f = detail::floor_sum_impl<std::uint64_t>(n, m, a, b);
        return a * (1ULL * n * (n - 1) / 2) + 1ULL * b * n - m * f;
    }

} // namespace math

#endif // floor_sum_HPP
