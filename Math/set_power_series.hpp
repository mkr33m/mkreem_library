#ifndef SET_POWER_SERIES_HPP
#define SET_POWER_SERIES_HPP

#include "subset_convolution.hpp"
#include <numeric>

template <typename T>
std::vector<T> set_power_series_mul(const std::vector<T>& f, const std::vector<T>& g) {
    return subset_convolution(f, g);
}

namespace set_series_detail {
template <typename T>
T inverse_constant(T x) {
    if constexpr (std::is_integral_v<T>) {
        if (x == 1 || (std::is_signed_v<T> && x == T(-1))) return x;
        throw std::domain_error("constant must be an integer unit");
    } else {
        if (x == T(0)) throw std::domain_error("constant must be a unit");
        if constexpr (zeta_detail::is_mint<T>) {
            if (std::gcd(x.val(), static_cast<unsigned>(T::mod())) != 1)
                throw std::domain_error("constant must be a unit modulo mod");
        }
        return T(1) / x;
    }
}

// 新しい変数 x について f = a + xb, x^2 = 0。
// log の上半分は b/a、逆元の上半分は -(b/a)/a。両者で b/a を共有する。
template <bool Log, typename T>
std::vector<T> inverse_or_log(const std::vector<T>& f) {
    zeta_detail::check_size(f.size());
    if constexpr (Log) {
        if (f[0] != T(1)) throw std::domain_error("log requires constant one");
    }
    std::vector<T> inv{T(1)};
    if constexpr (!Log) inv[0] = inverse_constant(f[0]);
    std::vector<T> result;
    if constexpr (Log) {
        result.reserve(f.size());
        result.push_back(T(0));
    }
    for (std::size_t h = 1; h < f.size(); h *= 2) {
        const std::vector<T> b(f.begin() + h, f.begin() + 2 * h);
        auto q = subset_convolution(inv, b);
        if constexpr (Log) {
            result.insert(result.end(), q.begin(), q.end());
            if (2 * h == f.size()) break;
        }
        auto high = subset_convolution(inv, q);
        for (const auto& x : high) inv.push_back(T(0) - x);
    }
    if constexpr (Log) return result;
    else return inv;
}
} // namespace set_series_detail

template <typename T>
std::vector<T> set_power_series_inv(const std::vector<T>& f) {
    return set_series_detail::inverse_or_log<false>(f);
}

template <typename T>
std::vector<T> set_power_series_log(const std::vector<T>& f) {
    return set_series_detail::inverse_or_log<true>(f);
}

template <typename T>
std::vector<T> set_power_series_exp(const std::vector<T>& f) {
    zeta_detail::check_size(f.size());
    if (f[0] != T(0)) throw std::domain_error("exp requires constant zero");
    std::vector<T> g{T(1)};
    g.reserve(f.size());
    // 最大要素を含むブロックを一つ選ぶ。exp(a + xb) = exp(a) + x b exp(a)。
    for (std::size_t h = 1; h < f.size(); h *= 2) {
        const std::vector<T> b(f.begin() + h, f.begin() + 2 * h);
        const auto high = subset_convolution(g, b);
        g.insert(g.end(), high.begin(), high.end());
    }
    return g;
}

#endif // SET_POWER_SERIES_HPP
