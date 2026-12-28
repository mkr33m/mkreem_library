#ifndef MATH_CRT_HPP
#define MATH_CRT_HPP

#include "detail/inv_gcd.hpp"
#include <cassert>
#include <climits>
#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

namespace math {

    // ax ≡ b (mod m) の全解を {最小非負解, 周期} で表す。解なしは {0, 0}。
    constexpr std::pair<long long, long long> linear_congruence(long long a, long long b, long long m) {
        assert(m > 0);
        const auto [g, inv] = detail::inv_gcd(detail::residue(a, m), m);
        if (g != 1) {
            if (b % g) return {0, 0};
            b /= g;
            m /= g;
        }
        const std::uint64_t x = detail::residue(b, m);
        if (m <= UINT32_MAX) return {x * inv % m, m};
        return {static_cast<long long>(__uint128_t(x) * inv % m), m};
    }

    namespace detail {

        // 正規化済み、m0 >= m1。x = r0 + t*m0 とおいて t を mod (m1/g) で解く。
        constexpr std::pair<long long, long long> merge_crt(long long r0, long long m0,
                                                            long long r1, long long m1) {
            if (m1 == 1) return {r0, m0};
            const long long a = m0 % m1;
            if (a == 0) {
                if (r0 % m1 != r1) return {0, 0};
                return {r0, m0};
            }
            const auto [g, inv] = inv_gcd(a, m1);
            long long d = r1 - r0;
            if (g != 1) {
                if (d % g) return {0, 0};
                d /= g;
                m1 /= g;
            }
            // m1 は縮約後の周期。m1^2 <= m0*m1 = lcm なので積も 64 bit で足りる。
            assert(__int128_t(m0) * m1 <= LLONG_MAX);
            const long long t = (d % m1) * inv % m1;
            const long long r = r0 + t * m0;
            const long long m = m0 * m1;
            return {r < 0 ? r + m : r, m};
        }

    } // namespace detail

    // 法は正で、最小公倍数が long long に収まること。互いに素でなくてもよい。
    constexpr std::pair<long long, long long> crt(long long r0, long long m0,
                                                  long long r1, long long m1) {
        r0 = detail::residue(r0, m0);
        r1 = detail::residue(r1, m1);
        if (m0 < m1) return detail::merge_crt(r1, m1, r0, m0);
        return detail::merge_crt(r0, m0, r1, m1);
    }

    inline std::pair<long long, long long> crt(const std::vector<long long>& r,
                                               const std::vector<long long>& m) {
        assert(r.size() == m.size());
        std::pair<long long, long long> ans{0, 1};
        for (std::size_t i = 0; i < r.size(); ++i) {
            ans = crt(ans.first, ans.second, r[i], m[i]);
            if (!ans.second) break;
        }
        return ans;
    }

} // namespace math

#endif // MATH_CRT_HPP
