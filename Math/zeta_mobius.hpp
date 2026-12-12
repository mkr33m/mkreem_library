#ifndef ZETA_MOBIUS_HPP
#define ZETA_MOBIUS_HPP

#include <algorithm>
#include <cstddef>
#include <functional>
#include <stdexcept>
#include <type_traits>
#include <vector>

#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__)) && !defined(MKREEM_ZETA_PORTABLE)
#include <immintrin.h>
#define MKREEM_ZETA_AVX2
#endif

namespace atcoder {
template <int m, std::enable_if_t<(1 <= m)>*> struct static_modint;
}

namespace zeta_detail {
using std::size_t;

inline void check_size(size_t n) {
    if (!n || (n & (n - 1))) throw std::invalid_argument("expected a power-of-two length");
}

template <typename T> inline constexpr bool is_mint = false;
template <int m, std::enable_if_t<(1 <= m)>* p>
inline constexpr bool is_mint<atcoder::static_modint<m, p>> = true;

enum class Kind { Subset, Superset, Hadamard };

// 下位ビットの全段をキャッシュに収まるブロック内で完了してから、ブロック間を結ぶ。
template <typename T, typename Run>
void blocks(size_t n, Run run) {
    size_t len = 1;
    while (len < n && len <= 16384 / sizeof(T)) len *= 2;
    for (size_t start = 0; start < n; start += len) run(start, len, 1);
    if (len < n) run(0, n, len);
}

template <Kind K, typename T, typename Op>
void portable(std::vector<T>& f, Op op) {
    blocks<T>(f.size(), [&](size_t start, size_t len, size_t first) {
        for (size_t h = first; h < len; h *= 2) {
            for (size_t base = start; base < start + len; base += 2 * h) {
                for (size_t i = base; i < base + h; ++i) {
                    if constexpr (K == Kind::Subset) f[i + h] = op(f[i + h], f[i]);
                    if constexpr (K == Kind::Superset) f[i] = op(f[i], f[i + h]);
                    if constexpr (K == Kind::Hadamard) {
                        T a = f[i], b = f[i + h];
                        f[i] = a + b;
                        f[i + h] = a - b;
                    }
                }
            }
        }
    });
}

#ifdef MKREEM_ZETA_AVX2
// ACL は公開された val / raw 経由で入出力する。クラスの内部表現には依存しない。
template <typename T>
struct Avx {
    static constexpr size_t lanes = 32 / sizeof(T);

    __attribute__((target("avx2")))
    static __m256i load(const T* a) {
        __m256i v;
        if constexpr (is_mint<T>) {
            unsigned tmp[8];
            for (int i = 0; i < 8; ++i) tmp[i] = a[i].val();
            __builtin_memcpy(&v, tmp, sizeof(v));
        } else {
            __builtin_memcpy(&v, a, sizeof(v));
        }
        return v;
    }

    __attribute__((target("avx2")))
    static void store(T* a, __m256i v) {
        if constexpr (is_mint<T>) {
            unsigned tmp[8];
            __builtin_memcpy(tmp, &v, sizeof(v));
            for (int i = 0; i < 8; ++i) a[i] = T::raw(tmp[i]);
        } else {
            __builtin_memcpy(a, &v, sizeof(v));
        }
    }

    template <bool Sub>
    __attribute__((target("avx2")))
    static __m256i combine(__m256i x, __m256i y) {
        if constexpr (sizeof(T) == 8)
            return Sub ? _mm256_sub_epi64(x, y) : _mm256_add_epi64(x, y);
        auto z = Sub ? _mm256_sub_epi32(x, y) : _mm256_add_epi32(x, y);
        if constexpr (is_mint<T>) {
            // 0 <= x,y < mod < 2^31。補正前後を符号なしで比較する。
            const auto p = _mm256_set1_epi32(T::mod());
            z = _mm256_min_epu32(z, Sub ? _mm256_add_epi32(z, p) : _mm256_sub_epi32(z, p));
        }
        return z;
    }

    // 1 レジスタ内の前半と後半を入れ替え、更新対象のレーンだけを選ぶ。
    template <Kind K, bool Sub, int Step>
    __attribute__((target("avx2")))
    static __m256i small(__m256i x) {
        const auto y = Step == 4 ? _mm256_permute2x128_si256(x, x, 1)
                                 : _mm256_shuffle_epi32(x, Step == 1 ? 0xb1 : 0x4e);
        constexpr int mask = Step == 1 ? 0xaa : Step == 2 ? 0xcc : 0xf0;
        if constexpr (K == Kind::Hadamard)
            return _mm256_blend_epi32(combine<false>(x, y), combine<true>(y, x), mask);
        constexpr int update = K == Kind::Subset ? mask : (mask ^ 0xff);
        return _mm256_blend_epi32(x, combine<Sub>(x, y), update);
    }

    template <Kind K, bool Sub>
    __attribute__((target("avx2")))
    static void run(T* a, size_t len, size_t first) {
        if (first == 1) {
            for (size_t i = 0; i < len; i += lanes) {
                auto v = load(a + i);
                if constexpr (lanes == 8) v = small<K, Sub, 1>(v);
                v = small<K, Sub, 2>(v);
                store(a + i, small<K, Sub, 4>(v));
            }
            first = lanes;
        }
        for (size_t h = first; h < len; h *= 2) {
            for (size_t base = 0; base < len; base += 2 * h) {
                for (size_t i = base; i < base + h; i += lanes) {
                    const auto x = load(a + i), y = load(a + i + h);
                    if constexpr (K == Kind::Subset) store(a + i + h, combine<Sub>(y, x));
                    if constexpr (K == Kind::Superset) store(a + i, combine<Sub>(x, y));
                    if constexpr (K == Kind::Hadamard) {
                        store(a + i, combine<false>(x, y));
                        store(a + i + h, combine<true>(x, y));
                    }
                }
            }
        }
    }
};
#endif

template <Kind K, bool Sub, typename T>
void transform(std::vector<T>& f) {
    check_size(f.size());
#ifdef MKREEM_ZETA_AVX2
    if constexpr ((std::is_integral_v<T> && (sizeof(T) == 4 || sizeof(T) == 8)) ||
                  (is_mint<T> && sizeof(T) == 4)) {
        if (f.size() >= 64 && __builtin_cpu_supports("avx2")) {
            blocks<T>(f.size(), [&](size_t start, size_t len, size_t first) {
                Avx<T>::template run<K, Sub>(f.data() + start, len, first);
            });
            return;
        }
    }
#endif
    portable<K>(f, std::conditional_t<Sub, std::minus<>, std::plus<>>{});
}

template <Kind K, typename T, typename Op>
void custom(std::vector<T>& f, Op& op) {
    check_size(f.size());
    portable<K>(f, std::ref(op));
}
} // namespace zeta_detail

template <typename T>
void subset_zeta_transform(std::vector<T>& f) {
    zeta_detail::transform<zeta_detail::Kind::Subset, false>(f);
}

template <typename T, typename Op>
void subset_zeta_transform(std::vector<T>& f, Op add) {
    zeta_detail::custom<zeta_detail::Kind::Subset>(f, add);
}

template <typename T>
void subset_mobius_transform(std::vector<T>& f) {
    zeta_detail::transform<zeta_detail::Kind::Subset, true>(f);
}

template <typename T, typename Op>
void subset_mobius_transform(std::vector<T>& f, Op sub) {
    zeta_detail::custom<zeta_detail::Kind::Subset>(f, sub);
}

template <typename T>
void superset_zeta_transform(std::vector<T>& f) {
    zeta_detail::transform<zeta_detail::Kind::Superset, false>(f);
}

template <typename T, typename Op>
void superset_zeta_transform(std::vector<T>& f, Op add) {
    zeta_detail::custom<zeta_detail::Kind::Superset>(f, add);
}

template <typename T>
void superset_mobius_transform(std::vector<T>& f) {
    zeta_detail::transform<zeta_detail::Kind::Superset, true>(f);
}

template <typename T, typename Op>
void superset_mobius_transform(std::vector<T>& f, Op sub) {
    zeta_detail::custom<zeta_detail::Kind::Superset>(f, sub);
}

#ifdef MKREEM_ZETA_AVX2
#undef MKREEM_ZETA_AVX2
#endif
#endif // ZETA_MOBIUS_HPP
