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

#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__)) && !defined(MKREEM_ZETA_PORTABLE)
// p = 998244353, 1000000007 専用。z = xy, m = floor(2^61/p) とおく。
// q = floor(floor(z/2^29) m / 2^32) は真の商と高々 1 しか違わない。
// 丸め前の過小評価は 2^29/p + p^2/2^61 < 1。従って 0 <= z-qp < 2p。
template <typename T>
__attribute__((target("avx2")))
void multiply(T* a, const T* b, size_t n) {
    const auto p = _mm256_set1_epi32(T::mod());
    const auto m = _mm256_set1_epi32(int((1ULL << 61) / T::mod()));
    for (size_t i = 0; i < n; i += 8) {
        const auto x = Avx<T>::load(a + i), y = Avx<T>::load(b + i);
        const auto even = _mm256_mul_epu32(x, y);
        const auto odd = _mm256_mul_epu32(_mm256_srli_epi64(x, 32), _mm256_srli_epi64(y, 32));
        const auto qe = _mm256_mul_epu32(_mm256_srli_epi64(even, 29), m);
        const auto qo = _mm256_mul_epu32(_mm256_srli_epi64(odd, 29), m);
        const auto q = _mm256_blend_epi32(_mm256_srli_epi64(qe, 32), qo, 0xaa);
        const auto z = _mm256_blend_epi32(even, _mm256_slli_epi64(odd, 32), 0xaa);
        const auto r = _mm256_sub_epi32(z, _mm256_mullo_epi32(q, p));
        Avx<T>::store(a + i, _mm256_min_epu32(r, _mm256_sub_epi32(r, p)));
    }
}

// 異なるビットの変換は可換。上位を先に確定し、下位の順変換・積・逆変換を
// 2 本の配列がキャッシュに収まる範囲で完結させる。
template <Kind K, typename T>
__attribute__((target("avx2")))
void convolve_blocks(T* a, T* b, size_t n) {
    const size_t block = std::min<size_t>(4096, n);
    if (block < n) {
        Avx<T>::template fused<K, false>(a, n, block);
        Avx<T>::template fused<K, false>(b, n, block);
    }
    for (size_t i = 0; i < n; i += block) {
        Avx<T>::template fused<K, false>(a + i, block, 1);
        Avx<T>::template fused<K, false>(b + i, block, 1);
        multiply(a + i, b + i, block);
        Avx<T>::template fused<K, true>(a + i, block, 1);
    }
    if (block < n) Avx<T>::template fused<K, true>(a, n, block);
}
#endif

template <Kind K, typename T>
std::vector<T> convolve(std::vector<T> a, std::vector<T> b) {
    if (a.size() != b.size()) throw std::invalid_argument("different lengths");
#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__)) && !defined(MKREEM_ZETA_PORTABLE)
    if constexpr (K != Kind::Hadamard && is_mint<T> && sizeof(T) == 4) {
        if constexpr (T::mod() == 998244353 || T::mod() == 1000000007) {
            if (a.size() >= 64 && __builtin_cpu_supports("avx2")) {
                check_size(a.size());
                convolve_blocks<K>(a.data(), b.data(), a.size());
                return a;
            }
        }
    }
#endif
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
