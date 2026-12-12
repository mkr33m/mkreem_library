#ifndef BITWISE_CONVOLUTION_HPP
#define BITWISE_CONVOLUTION_HPP

#include "zeta_mobius.hpp"
#include <cstdint>
#include <utility>

template <typename T>
void walsh_hadamard_transform(std::vector<T>& f) {
    zeta_detail::transform<zeta_detail::Kind::Hadamard, false>(f);
}

template <typename T>
void inverse_walsh_hadamard_transform(std::vector<T>& f) {
    zeta_detail::check_size(f.size());
    if (f.size() == 1) return;
    if constexpr (std::is_integral_v<T>) {
        static_assert(std::is_signed_v<T>, "use signed integers or a field for inverse FWHT");
        // 先に 2 で割ってから足す。正負の奇数が混在する場合も余りを補正する。
        for (std::size_t h = 1; h < f.size(); h *= 2) {
            for (std::size_t base = 0; base < f.size(); base += 2 * h) {
                for (std::size_t i = base; i < base + h; ++i) {
                    const T a = f[i], b = f[i + h];
                    if ((a % 2 == 0) != (b % 2 == 0))
                        throw std::domain_error("non-integral inverse FWHT");
                    f[i] = a / 2 + b / 2 + (a % 2 + b % 2) / 2;
                    f[i + h] = a / 2 - b / 2 + (a % 2 - b % 2) / 2;
                }
            }
        }
    } else {
        if constexpr (zeta_detail::is_mint<T>) {
            if (T::mod() % 2 == 0) throw std::domain_error("inverse FWHT needs an odd modulus");
        }
        const T inv = T(1) / T(f.size());
        walsh_hadamard_transform(f);
        for (auto& x : f) x = x * inv;
    }
}

namespace zeta_detail {
template <Kind K, bool Inverse, typename T>
void convert(std::vector<T>& f) {
    if constexpr (K != Kind::Hadamard) transform<K, Inverse>(f);
    else if constexpr (Inverse) inverse_walsh_hadamard_transform(f);
    else walsh_hadamard_transform(f);
}

template <Kind K, typename T>
std::vector<T> convolve(std::vector<T> a, std::vector<T> b) {
    if (a.size() != b.size()) throw std::invalid_argument("different lengths");
    convert<K, false>(a);
    convert<K, false>(b);
    for (size_t i = 0; i < a.size(); ++i) a[i] = a[i] * b[i];
    convert<K, true>(a);
    return a;
}

template <Kind K, typename T>
std::vector<T> power(std::vector<T> a, long long k) {
    check_size(a.size());
    if (k < 0) throw std::invalid_argument("negative exponent");
    if (k == 0) {
        std::fill(a.begin(), a.end(), T(0));
        a[K == Kind::Superset ? a.size() - 1 : 0] = T(1);
        return a;
    }
    if (k == 1) return a;
    convert<K, false>(a);
    for (auto& x : a) {
        T y = T(1);
        for (auto e = k; e; e >>= 1) {
            if (e & 1) y = y * x;
            if (e > 1) x = x * x;
        }
        x = y;
    }
    convert<K, true>(a);
    return a;
}
} // namespace zeta_detail

template <typename T>
std::vector<T> or_convolution(std::vector<T> a, std::vector<T> b) {
    return zeta_detail::convolve<zeta_detail::Kind::Subset>(std::move(a), std::move(b));
}

template <typename T>
std::vector<T> or_convolution_pow(std::vector<T> a, long long k) {
    return zeta_detail::power<zeta_detail::Kind::Subset>(std::move(a), k);
}

template <typename T>
std::vector<T> and_convolution(std::vector<T> a, std::vector<T> b) {
    return zeta_detail::convolve<zeta_detail::Kind::Superset>(std::move(a), std::move(b));
}

template <typename T>
std::vector<T> and_convolution_pow(std::vector<T> a, long long k) {
    return zeta_detail::power<zeta_detail::Kind::Superset>(std::move(a), k);
}

template <typename T>
std::vector<T> xor_convolution(std::vector<T> a, std::vector<T> b) {
    return zeta_detail::convolve<zeta_detail::Kind::Hadamard>(std::move(a), std::move(b));
}

template <typename T>
std::vector<T> xor_convolution_pow(std::vector<T> a, long long k) {
    return zeta_detail::power<zeta_detail::Kind::Hadamard>(std::move(a), k);
}

#endif // BITWISE_CONVOLUTION_HPP
