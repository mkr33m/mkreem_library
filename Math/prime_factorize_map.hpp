#ifndef prime_factorize_map_HPP
#define prime_factorize_map_HPP

#include <map>
#include "detail/factorization.hpp"

template<class T>
std::map<T, int> prime_factorize_map(T N) {
    std::map<T, int> res;
    if (N <= 0) return {{N, 1}};
    for (auto [p, e] : factorization_detail::factorize(N))
        res.emplace_hint(res.end(), p, e);
    return res;
}

#endif // prime_factorize_map_HPP
