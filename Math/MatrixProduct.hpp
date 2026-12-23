#ifndef MatrixProduct_HPP
#define MatrixProduct_HPP

#include <algorithm>
#include <cstdint>
#include <type_traits>
#include <utility>
#include <vector>
#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__))
#include <immintrin.h>
#endif
#include "../Others/Ops.hpp"

// ACL を利用しないコードには modint.hpp の依存を追加しない。
namespace atcoder {
template <int m, std::enable_if_t<(1 <= m)>*> struct static_modint;
template <int id> struct dynamic_modint;
}

namespace matrix_detail {
using U64 = std::uint64_t;
template <typename T> inline constexpr bool is_static_mint = false;
template <int m, std::enable_if_t<(1 <= m)>* p>
inline constexpr bool is_static_mint<atcoder::static_modint<m, p>> = true;
template <typename T> inline constexpr bool is_dynamic_mint = false;
template <int id> inline constexpr bool is_dynamic_mint<atcoder::dynamic_modint<id>> = true;
template <typename Ops> inline constexpr bool fast_mod =
    std::is_same_v<Ops, AddMulOps<typename Ops::T>> && is_static_mint<typename Ops::T>;

template <typename T, typename = void> struct Comparable : std::false_type {};
template <typename T>
struct Comparable<T, std::void_t<decltype(bool(std::declval<const T&>() == std::declval<const T&>()))>>
    : std::true_type {};

// 等間隔だと特定の列だけを拾いやすい。64 区画から 1 点ずつ位置をずらして取る。
inline std::size_t sample_index(std::size_t size, unsigned i) {
    const std::size_t width = size / 64;
    const unsigned x = (i + 1) * 0x9e3779b9u;
    return i * width + (x ^ (x >> 16)) % width;
}

// 判定は性能だけに影響し、零元と一致する項だけを飛ばす。
template <typename Ops>
bool sparse(const std::vector<typename Ops::T>& a) {
    if constexpr (Comparable<typename Ops::T>::value) {
        if (a.size() >= 128) {
            int zeros = 0;
            const auto z = Ops::zero();
            for (int i = 0; i < 64; ++i)
                zeros += bool(a[sample_index(a.size(), i)] == z);
            return zeros >= (fast_mod<Ops> ? 48 : 16);
        }
    }
    return false;
}

template <typename Ops, bool SkipZero>
void product(const std::vector<typename Ops::T>& a, const std::vector<typename Ops::T>& b,
             std::vector<typename Ops::T>& c, int n, int m, int l) {
    using T = typename Ops::T;
    // 小行列は単一ブロック。k の昇順と左右の順序を保つ。
    const std::size_t block = SkipZero || b.size() <= 32768 / sizeof(T) ? m : 64;
    for (std::size_t kk = 0; kk < std::size_t(m); kk += block) {
        const std::size_t end = std::min(kk + block, std::size_t(m));
        for (int i = 0; i < n; ++i) {
            auto dst = c.begin() + std::size_t(i) * l;
            for (std::size_t k = kk; k < end; ++k) {
                const T x = a[std::size_t(i) * m + k];
                if constexpr (SkipZero) {
                    if (x == Ops::zero()) continue;
                }
                const auto src = b.begin() + k * l;
                for (int j = 0; j < l; ++j)
                    dst[j] = Ops::add(dst[j], Ops::mul(x, src[j]));
            }
        }
    }
}

// 途中の値を 2^63 未満に戻す。fold は p の倍数、1 区間の増分は fold 以下。
template <int P>
struct LazyMod {
    static constexpr U64 high = U64(1) << 63;
    static constexpr U64 fold = high / P * P;
    static constexpr U64 square = U64(P - 1) * (P - 1);
    static constexpr int batch = int(std::min<U64>(256, fold / (square ? square : 1)));
    static U64 reduce(U64 x) { return x - ((U64(0) - (x >> 63)) & fold); }
};

template <typename T>
void mod_product(const T* a, const T* b, T* c, int n, int m, int l) {
    using Mod = LazyMod<T::mod()>;
    constexpr int width = 128;
    for (std::size_t j = 0; j < std::size_t(l); j += width) {
        const int len = std::min<std::size_t>(width, l - j);
        for (int i = 0; i < n; ++i) {
            alignas(64) U64 s[width];
            std::fill_n(s, len, 0);
            for (int k = 0; k < m;) {
                const int end = k + std::min(Mod::batch, m - k);
                for (; k < end; ++k) {
                    U64 x = a[std::size_t(i) * m + k].val();
                    const auto* row = b + std::size_t(k) * l + j;
                    for (int t = 0; t < len; ++t) s[t] += x * row[t].val();
                }
                if (k < m)
                    for (int t = 0; t < len; ++t) s[t] = Mod::reduce(s[t]);
            }
            for (int t = 0; t < len; ++t)
                c[std::size_t(i) * l + j + t] = T::raw(s[t] % T::mod());
        }
    }
}

#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__))
// 6 行 × 2 ベクトルの外積を加算。連続でない右辺をパネルにまとめて再利用する。
// vector_size を使い、整数積と浮動小数点積でループの実装を共有する。
template <typename T>
__attribute__((target("avx2,fma")))
void numeric_product(const T* a, const T* b, T* c, int n, int m, int l) {
    typedef T V __attribute__((vector_size(32)));
    constexpr int width = 64 / sizeof(T);
    std::vector<T> panel(std::size_t(m) * width);
    int h = n / 6 * 6;
    for (int j = 0; j < l;) {
        int len = std::min(width, l - j);
        for (int k = 0; k < m; ++k) {
            auto* dst = panel.data() + std::size_t(k) * width;
            std::copy_n(b + std::size_t(k) * l + j, len, dst);
            std::fill(dst + len, dst + width, T(0));
        }
        for (int i = 0; i < h; i += 6) {
            V s[12] = {};
            for (int k = 0; k < m; ++k) {
                const T* src = panel.data() + std::size_t(k) * width;
                V v, w;
                __builtin_memcpy(&v, src, sizeof(V));
                __builtin_memcpy(&w, src + width/2, sizeof(V));
                #pragma GCC unroll 6
                for (int r = 0; r < 6; ++r) {
                    const auto x = a[std::size_t(i + r) * m + k];
                    s[2*r] += x * v;
                    s[2*r+1] += x * w;
                }
            }
            #pragma GCC unroll 6
            for (int r = 0; r < 6; ++r) {
                T tmp[width];
                __builtin_memcpy(tmp, &s[2*r], sizeof(V));
                __builtin_memcpy(tmp + width/2, &s[2*r+1], sizeof(V));
                std::copy_n(tmp, len, c + std::size_t(i + r) * l + j);
            }
        }
        j += len;
    }
    for (int i = h; i < n; ++i)
        for (int k = 0; k < m; ++k) {
            T x = a[std::size_t(i) * m + k];
            for (int j = 0; j < l; ++j) c[std::size_t(i) * l + j] += x * b[std::size_t(k) * l + j];
        }
}

// 2^32 の倍数 F を選ぶと s と s-F の下位 32 bit は一致する。
// s < F から batch 項加えても s < 2F <= 2^64。符号なしの min で [0,F) に戻す。
template <typename T>
__attribute__((target("avx2")))
void avx_product(const T* a, const T* b, T* c, int n, int m, int l) {
    constexpr U64 p = T::mod();
    constexpr U64 fold = ((U64(1) << 31) / p * p) << 32;
    constexpr U64 square = (p - 1) * (p - 1);
    constexpr int batch = int(std::min<U64>(256, fold / (square ? square : 1)));
    constexpr int height = 6;
    const auto neg = _mm256_set1_epi64x(-static_cast<long long>(fold / 2) * 2);
    const auto shuffle = _mm256_setr_epi32(0,4,1,5,2,6,3,7);
    std::vector<unsigned> panel(std::size_t(m) * 8);
    for (int j = 0; j < l;) {
        int width = std::min(8, l - j);
        for (int k = 0; k < m; ++k) {
            const T* row = b + std::size_t(k)*l + j;
            unsigned v[8] = {};
            if (width == 8) {
                for (int t = 0; t < 8; ++t) v[t] = row[t].val();
            } else {
                for (int t = 0; t < width; ++t) v[t] = row[t].val();
            }
            const auto packed = _mm256_permutevar8x32_epi32(
                _mm256_loadu_si256(reinterpret_cast<const __m256i*>(v)), shuffle);
            _mm256_storeu_si256(reinterpret_cast<__m256i*>(panel.data() + std::size_t(k)*8), packed);
        }
        for (int i = 0; i < n;) {
            const int rows = std::min(height, n - i);
            const T* src[height];
            for (int r = 0; r < height; ++r)
                src[r] = a + std::size_t(i + (r < rows ? r : 0))*m;
            __m256i s[height*2] = {};
            for (int k = 0; k < m;) {
                const int end = k + std::min(m - k, batch);
                for (; k < end; ++k) {
                    const auto v = _mm256_loadu_si256(
                        reinterpret_cast<const __m256i*>(panel.data() + std::size_t(k)*8));
                    const auto w = _mm256_srli_epi64(v, 32);
                    #pragma GCC unroll 6
                    for (int r = 0; r < height; ++r) {
                        const auto x = _mm256_set1_epi32(src[r][k].val());
                        s[2*r] = _mm256_add_epi64(s[2*r], _mm256_mul_epu32(x, v));
                        s[2*r+1] = _mm256_add_epi64(s[2*r+1], _mm256_mul_epu32(x, w));
                    }
                }
                #pragma GCC unroll 12
                for (int t = 0; t < 2*height; ++t)
                    s[t] = _mm256_min_epu32(s[t], _mm256_add_epi32(s[t], neg));
            }
            for (int r = 0; r < rows; ++r) {
                alignas(32) U64 tmp[8];
                _mm256_store_si256(reinterpret_cast<__m256i*>(tmp), s[2*r]);
                _mm256_store_si256(reinterpret_cast<__m256i*>(tmp+4), s[2*r+1]);
                for (int t = 0; t < width; ++t)
                    c[std::size_t(i+r)*l + j + t] = T::raw(tmp[t] % p);
            }
            i += rows;
        }
        j += width;
    }
}
#endif

// 疎な左辺では各行の非零項だけをまとめ、係数ごとの剰余を省く。
template <typename T>
void sparse_mod_product(const T* a, const T* b, T* c, int n, int m, int l) {
    using Mod = LazyMod<T::mod()>;
    std::vector<U64> s(l);
    for (int i = 0; i < n; ++i) {
        int count = 0;
        std::fill(s.begin(), s.end(), 0);
        for (int k = 0; k < m; ++k) {
            U64 x = a[std::size_t(i)*m+k].val();
            if (!x) continue;
            const auto* src = b + std::size_t(k) * l;
            for (int j = 0; j < l; ++j) s[j] += x * src[j].val();
            if (++count == Mod::batch) {
                for (auto& v : s) v = Mod::reduce(v);
                count = 0;
            }
        }
        for (int j = 0; j < l; ++j) c[std::size_t(i)*l+j] = T::raw(s[j] % T::mod());
    }
}

template <typename Ops>
void multiply(const std::vector<typename Ops::T>& a, const std::vector<typename Ops::T>& b,
              std::vector<typename Ops::T>& c, int n, int m, int l) {
    if (!n || !m || !l) return;
    if constexpr (Comparable<typename Ops::T>::value) {
        if (sparse<Ops>(a)) {
            if constexpr (fast_mod<Ops>)
                return sparse_mod_product(a.data(), b.data(), c.data(), n, m, l);
            else return product<Ops, true>(a, b, c, n, m, l);
        }
    }
    if constexpr (fast_mod<Ops>) {
        if (m >= 8) {
#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__))
            if (n >= 16 && l >= 8 && __builtin_cpu_supports("avx2"))
                return avx_product(a.data(), b.data(), c.data(), n, m, l);
#endif
            return mod_product(a.data(), b.data(), c.data(), n, m, l);
        }
    }
#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__))
    using T = typename Ops::T;
    if constexpr (std::is_same_v<Ops, AddMulOps<T>> &&
                  (std::is_same_v<T, double> || std::is_same_v<T, float> ||
                   std::is_same_v<T, int> || std::is_same_v<T, unsigned>)) {
        if (n >= 24 && m >= 16 && l >= 16 &&
            __builtin_cpu_supports("avx2") && __builtin_cpu_supports("fma"))
            return numeric_product(a.data(), b.data(), c.data(), n, m, l);
    }
#endif
    product<Ops, false>(a, b, c, n, m, l);
}
} // namespace matrix_detail

#endif // MatrixProduct_HPP
