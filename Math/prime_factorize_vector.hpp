#ifndef prime_factorize_vector_HPP
#define prime_factorize_vector_HPP

#include <tuple>
#include <utility>
#include <vector>
#include "detail/factorization.hpp"

template<class T>
std::vector<std::pair<T, int>> prime_factorize_vector(T N) {
    if (N <= 0) return {{N, 1}};
    const auto factors = factorization_detail::factorize(N);
    std::vector<std::pair<T, int>> res;
    res.reserve(factors.end() - factors.begin());
    for (auto [p, e] : factors) res.emplace_back(p, e);
    return res;
}

#endif // prime_factorize_vector_HPP
