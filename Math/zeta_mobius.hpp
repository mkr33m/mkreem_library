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
template <typename T, size_t Bytes = 32768, typename Run>
void blocks(size_t n, Run run) {
    size_t len = 1;
    while (len < n && len <= (Bytes / 2) / sizeof(T)) len *= 2;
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

    __attribute__((target("avx2"), always_inline))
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

    __attribute__((target("avx2"), always_inline))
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
    __attribute__((target("avx2"), always_inline))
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

    // FWHT では両側を更新する。
    template <int Step>
    __attribute__((target("avx2"), always_inline))
    static __m256i hadamard_step(__m256i x) {
        const auto y = Step == 4 ? _mm256_permute2x128_si256(x, x, 1)
                                 : _mm256_shuffle_epi32(x, Step == 1 ? 0xb1 : 0x4e);
        constexpr int mask = Step == 1 ? 0xaa : Step == 2 ? 0xcc : 0xf0;
        return _mm256_blend_epi32(combine<false>(x, y), combine<true>(y, x), mask);
    }

    // 更新しない側に 0 を入れて、各段の blend を省く。
    template <Kind K, bool Sub>
    __attribute__((target("avx2"), always_inline))
    static __m256i low(__m256i x) {
        constexpr bool up = K == Kind::Subset;
        if constexpr (lanes == 8)
            x = combine<Sub>(x, up ? _mm256_slli_epi64(x, 32) : _mm256_srli_epi64(x, 32));
        x = combine<Sub>(x, up ? _mm256_slli_si256(x, 8) : _mm256_srli_si256(x, 8));
        return combine<Sub>(x, _mm256_permute2x128_si256(x, x, up ? 0x08 : 0x81));
    }

    // 連続する複数段をレジスタ上で完了。上位集合ではブロック番号を反転する。
    template <Kind K, bool Sub, size_t Count, bool First = false>
    __attribute__((target("avx2"), always_inline))
    static void group(T* a, size_t h) {
        constexpr size_t flip = K == Kind::Subset ? 0 : Count - 1;
        __m256i x[Count];
#pragma GCC unroll 8
        for (size_t j = 0; j < Count; ++j) {
            x[j] = load(a + (j ^ flip) * h);
            if constexpr (First) x[j] = low<K, Sub>(x[j]);
        }
#pragma GCC unroll 3
        for (size_t d = 1; d < Count; d *= 2)
#pragma GCC unroll 8
            for (size_t j = 0; j < Count; ++j)
                if (j & d) x[j] = combine<Sub>(x[j], x[j - d]);
#pragma GCC unroll 8
        for (size_t j = First ? 0 : 1; j < Count; ++j)
            store(a + (j ^ flip) * h, x[j]);
    }

    template <Kind K, bool Sub>
    __attribute__((target("avx2")))
    static void fused(T* a, size_t len, size_t h) {
        if (h == 1) {
            h = lanes * 4;
            for (size_t i = 0; i < len; i += h)
                group<K, Sub, 4, true>(a + i, lanes);
        }
        for (; h * 8 <= len; h *= 8)
            for (size_t base = 0; base < len; base += h * 8)
                for (size_t i = base; i < base + h; i += lanes)
                    group<K, Sub, 8>(a + i, h);
        if (h * 4 == len) {
            for (size_t i = 0; i < h; i += lanes) group<K, Sub, 4>(a + i, h);
        } else if (h * 2 == len) {
            for (size_t i = 0; i < h; i += lanes) group<K, Sub, 2>(a + i, h);
        }
    }

    __attribute__((target("avx2")))
    static void hadamard(T* a, size_t len, size_t first) {
        if (first == 1) {
            for (size_t i = 0; i < len; i += lanes) {
                auto v = load(a + i);
                if constexpr (lanes == 8) v = hadamard_step<1>(v);
                v = hadamard_step<2>(v);
                store(a + i, hadamard_step<4>(v));
            }
            first = lanes;
        }
        for (size_t h = first; h < len; h *= 2) {
            for (size_t base = 0; base < len; base += 2 * h) {
                for (size_t i = base; i < base + h; i += lanes) {
                    const auto x = load(a + i), y = load(a + i + h);
                    store(a + i, combine<false>(x, y));
                    store(a + i + h, combine<true>(x, y));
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
            constexpr size_t bytes = K == Kind::Hadamard ? 32768 : 16384;
            blocks<T, bytes>(f.size(), [&](size_t start, size_t len, size_t first) {
                if constexpr (K == Kind::Hadamard) Avx<T>::hadamard(f.data() + start, len, first);
                else Avx<T>::template fused<K, Sub>(f.data() + start, len, first);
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
