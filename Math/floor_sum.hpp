#ifndef floor_sum_HPP
#define floor_sum_HPP

#include <cassert>
#include <cstdint>
#include <numeric>

namespace math::detail {

    // 余り x -> z = (x+a) mod m の各巡回で、g = gcd(a,m), c = x mod g とする。
    // D(z)-D(x) = x+z-2c+g-m の右辺は一周で累積 0。D と C(x) = 2(x-c)+g を格納。
    struct FloorTable {
        static constexpr int limit = 32;
        // 反転後は 1 <= a <= m/2。法 m ごとに m*floor(m/2) 要素。
        std::uint64_t reciprocal[limit + 1]{};
        std::uint16_t offset[limit + 1]{};
        std::uint16_t data[limit * (limit + 1) * (2 * limit + 1) / 12]{};

        constexpr FloorTable() {
            int pos = 0;
            for (int m = 2; m <= limit; ++m) {
                offset[m] = pos;
                reciprocal[m] = UINT64_MAX / m + 1;
                for (int a = 1; 2 * a <= m; ++a) {
                    const int g = std::gcd(m, a);
                    for (int c = 0; c < g; ++c) {
                        int x = c, d = 512;
                        do {
                            const int z = (x + a) % m;
                            const int coef = 2 * (x - c) + g;
                            assert(0 <= d && d < 1024 && coef < 64);
                            data[pos + x] = (coef << 10) | d;
                            d += x + z - 2 * c + g - m;
                            x = z;
                        } while (x != c);
                        assert(d == 512);
                    }
                    pos += m;
                }
            }
        }
    };
    inline constexpr FloorTable floor_table{};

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
        U reversed = 0;
        for (;;) {
            // H = 2F - q(n-1) + n は添字 1..n-1 を逆順にしても不変。
            // 初回から a <= m/2 にする。反転時は商を n-q にし、両端の交換を遅延する。
            const U mask = 0u - (a > m - a);
            reversed ^= mask;
            q = (q ^ mask) + ((n + 1) & mask);
            a = a > m - a ? m - a : a;
            if (!q) return (twice + n) / 2;
            if (m <= FloorTable::limit) {
                // D の差を足すと mH = n(C(b)+C(r))/2 + D(b)-D(r)。
                const U pos = floor_table.offset[m] + (a - 1) * m;
                const U x = floor_table.data[pos + b], z = floor_table.data[pos + r];
                const U coef = ((x >> 10) + (z >> 10)) / 2;
                const W mh = W(n) * coef + ((x ^ reversed) & 1023) - ((z ^ reversed) & 1023);
                // mh < 2^64 かつ m で割り切れるため、切り上げた逆数の誤差は 1 未満。
                const W h = (__uint128_t(mh) * floor_table.reciprocal[m]) >> 64;
                return (twice + h) / 2;
            }
            const U k = m / a, u = m % a;
            const U t = r / a, right = r % a;
            const U v = b / a, left = b % a;
            // 転置で H の差は q(v+t) + (t-v)。逆向きなら t-v の符号だけが変わる。
            // ~t - ~v = v - t を利用し、twice の更新は 64 bit で行う。
            const U x = t ^ reversed, z = v ^ reversed;
            twice += W(q) * (W(v) + t) + x - z;
            const U next = n - k * q + z - x;
            n = q;
            q = next;
            m = a;
            a = u;
            b = right;
            r = left;
        }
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
