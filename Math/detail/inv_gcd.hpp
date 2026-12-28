#ifndef MATH_DETAIL_INV_GCD_HPP
#define MATH_DETAIL_INV_GCD_HPP

#include <cassert>
#include <cstdint>
#include <utility>

namespace math::detail {

    constexpr long long residue(long long a, long long m) {
        assert(m >= 1);
        if (static_cast<unsigned long long>(a) < static_cast<unsigned long long>(m)) return a;
        a %= m;
        return a < 0 ? a + m : a;
    }

    // 0 <= a < m。g = gcd(a,m) と (a/g)^(-1) mod (m/g) を同時に求める。
    // b ≡ -x*a0, a ≡ y*a0 (mod m), b*y + a*x = m を保つ。
    // 係数は非負で m 以下。互除法を 2 段ずつ進め、余り 1 で打ち切る。
    template<class U>
    constexpr std::pair<long long, long long> inverse_euclid(U a, U m) {
        if (!a) return {m, 0};
        U b = m, x = 0, y = 1;
        while (a != 1) {
            x += (b / a) * y;
            b %= a;
            if (b <= 1) {
                if (b == 1) return {1, m - x};
                return {a, y};
            }
            y += (a / b) * x;
            a %= b;
            if (!a) return {b, y - x};
        }
        return {1, y};
    }

    constexpr std::pair<long long, long long> inv_gcd(long long a, long long m) {
        if (m <= UINT32_MAX) return inverse_euclid(std::uint32_t(a), std::uint32_t(m));
        return inverse_euclid(std::uint64_t(a), std::uint64_t(m));
    }

} // namespace math::detail

#endif // MATH_DETAIL_INV_GCD_HPP
