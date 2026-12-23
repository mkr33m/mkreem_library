#ifndef enum_divisors_HPP
#define enum_divisors_HPP

#include <vector>
#include "detail/divisors.hpp"
#include "detail/factorization.hpp"

// 正の約数を昇順に書き込む。N <= 0 では空。
template<class T>
void enum_divisors_into(T N, std::vector<T>& out) {
    if (N <= 0) {
        out.clear();
        return;
    }
    const auto factors = factorization_detail::factorize(N);
    divisors_detail::sorted_divisors_into(factors.begin(), factors.end(), out);
}

template<class T>
std::vector<T> enum_divisors(T N) {
    std::vector<T> res;
    enum_divisors_into(N, res);
    return res;
}

#endif // enum_divisors_HPP
