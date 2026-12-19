#ifndef enum_divisors_HPP
#define enum_divisors_HPP

#include <vector>
#include "detail/divisors.hpp"
#include "detail/factorization.hpp"

// 正の約数を昇順に返す。N <= 0 では空。
template<class T>
std::vector<T> enum_divisors(T N) {
    if (N <= 0) return {};
    const auto factors = factorization_detail::factorize(N);
    return divisors_detail::sorted_divisors<T>(factors.begin(), factors.end());
}

#endif // enum_divisors_HPP
