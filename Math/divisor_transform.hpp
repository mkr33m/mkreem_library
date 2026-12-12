#ifndef DIVISOR_TRANSFORM_HPP
#define DIVISOR_TRANSFORM_HPP

#include "osa_k.hpp"
#include <limits>
#include <stdexcept>
#include <utility>
#include <vector>

namespace divisor_detail {
inline std::vector<int> primes(std::size_t size, const osa_k* sieve) {
    if (size <= 2) return {};
    if (size > std::size_t(std::numeric_limits<int>::max()))
        throw std::length_error("length exceeds the osa_k limit");
    const int n = static_cast<int>(size - 1);
    if (sieve) return sieve->primes_up_to(n);
    return osa_k(n).primes_up_to(n);
}

// 素数 p ごとの鎖 i, ip, ip^2, ... を累積する。逆変換は同じ鎖を逆順にたどる。
template <bool Multiple, bool Inverse, typename T>
void transform(std::vector<T>& f, const std::vector<int>& ps) {
    for (std::size_t p : ps) {
        const auto last = (f.size() - 1) / p;
        auto update = [&](std::size_t i) {
            const auto dst = Multiple ? i : i * p, src = Multiple ? i * p : i;
            if constexpr (Inverse) f[dst] = f[dst] - f[src];
            else f[dst] = f[dst] + f[src];
        };
        if constexpr (Multiple == Inverse) {
            for (std::size_t i = 1; i <= last; ++i) update(i);
        } else {
            for (std::size_t i = last; i > 0; --i) update(i);
        }
    }
}

template <bool Gcd, typename T>
std::vector<T> convolve(std::vector<T> a, std::vector<T> b, const osa_k* sieve) {
    if (a.size() != b.size()) throw std::invalid_argument("different lengths");
    const auto ps = primes(a.size(), sieve);
    transform<Gcd, false>(a, ps);
    transform<Gcd, false>(b, ps);
    if (!a.empty()) a[0] = T(0);
    for (std::size_t i = 1; i < a.size(); ++i) a[i] = a[i] * b[i];
    transform<Gcd, true>(a, ps);
    return a;
}
} // namespace divisor_detail

template <typename T>
void divisor_zeta_transform(std::vector<T>& f, const osa_k* sieve = nullptr) {
    divisor_detail::transform<false, false>(f, divisor_detail::primes(f.size(), sieve));
}

template <typename T>
void divisor_mobius_transform(std::vector<T>& f, const osa_k* sieve = nullptr) {
    divisor_detail::transform<false, true>(f, divisor_detail::primes(f.size(), sieve));
}

template <typename T>
void multiple_zeta_transform(std::vector<T>& f, const osa_k* sieve = nullptr) {
    divisor_detail::transform<true, false>(f, divisor_detail::primes(f.size(), sieve));
}

template <typename T>
void multiple_mobius_transform(std::vector<T>& f, const osa_k* sieve = nullptr) {
    divisor_detail::transform<true, true>(f, divisor_detail::primes(f.size(), sieve));
}

template <typename T>
std::vector<T> gcd_convolution(std::vector<T> a, std::vector<T> b, const osa_k* sieve = nullptr) {
    return divisor_detail::convolve<true>(std::move(a), std::move(b), sieve);
}

template <typename T>
std::vector<T> lcm_convolution(std::vector<T> a, std::vector<T> b, const osa_k* sieve = nullptr) {
    return divisor_detail::convolve<false>(std::move(a), std::move(b), sieve);
}

#endif // DIVISOR_TRANSFORM_HPP
