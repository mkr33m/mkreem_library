#ifndef prime_factorize_vector_HPP
#define prime_factorize_vector_HPP

#include <tuple>
#include <utility>
#include <vector>
#include "detail/factorization.hpp"

// 出力を上書きする。十分な容量があれば出力用の再確保は行わない。
template<class T>
void prime_factorize_into(T N, std::vector<std::pair<T, int>>& out) {
    out.clear();
    if (N <= 0) {
        out.emplace_back(N, 1);
        return;
    }
    const auto factors = factorization_detail::factorize(N);
    out.reserve(factors.end() - factors.begin());
    for (auto [p, e] : factors) out.emplace_back(p, e);
}

template<class T>
std::vector<std::pair<T, int>> prime_factorize_vector(T N) {
    if constexpr (sizeof(T) > sizeof(factorization_detail::U64)) {
        if (N <= 0) return {{N, 1}};
        return factorization_detail::factorize(N);
    } else {
        std::vector<std::pair<T, int>> res;
        prime_factorize_into(N, res);
        return res;
    }
}

#endif // prime_factorize_vector_HPP
