#ifndef MKREEM_DETAIL_BINOM_EXACT_HPP
#define MKREEM_DETAIL_BINOM_EXACT_HPP

#include <algorithm>
#include <limits>
#include <numeric>
#include <optional>

namespace binom_detail {

// k を半分以下にすると途中の二項係数も単調に増える。
template<class Int>
inline std::optional<Int> try_exact(long long n, long long k) {
    static_assert(std::numeric_limits<Int>::is_integer && sizeof(Int) <= 16);
    if (k < 0 || k > n) return Int(0);
    k = std::min(k, n - k);
    constexpr auto limit = std::numeric_limits<Int>::max();
    Int x = 1;
    for (long long i = 1; i <= k; ++i) {
        const long long a = n - i + 1;
        if constexpr (sizeof(Int) <= 8) {
            const auto next = static_cast<unsigned __int128>(x) * a / i;
            if (next > static_cast<unsigned __int128>(limit)) return std::nullopt;
            x = Int(next);
        } else {
            // 128 bit では先に約分する。i/g と a/g は互いに素なので i/g は x を割る。
            const long long g = std::gcd(a, i);
            x /= i / g;
            if (x > limit / (a / g)) return std::nullopt;
            x *= a / g;
        }
    }
    return x;
}

} // namespace binom_detail

#endif // MKREEM_DETAIL_BINOM_EXACT_HPP
