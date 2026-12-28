#ifndef MKREEM_DETAIL_RECURRENCE_NTT_HPP
#define MKREEM_DETAIL_RECURRENCE_NTT_HPP

#include <cstdint>
#include <cstring>
#include <type_traits>
#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__)) && !defined(MKREEM_RECURRENCE_PORTABLE)
#include <immintrin.h>
#define MKREEM_RECURRENCE_AVX2
#endif

#if defined(__GNUC__) && defined(NDEBUG)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-variable"
#endif
#include "../../ac-library/atcoder/convolution.hpp"
#if defined(__GNUC__) && defined(NDEBUG)
#pragma GCC diagnostic pop
#endif

namespace recurrence_detail {
// ACL と同じビット反転順・正規化なし。多数の同じ長さの変換で根の表を共有する。
template<class Mint>
class Ntt {
    using Poly = std::vector<Mint>;
    static constexpr int mod = Mint::mod();
#ifdef MKREEM_RECURRENCE_AVX2
    using V = __m256i;
    std::vector<unsigned> w, q;

    __attribute__((target("avx2"), always_inline))
    static V get(const void* p) {
        V result;
        std::memcpy(&result, p, sizeof(V));
        return result;
    }
    // 幅 8 未満のときはベクトルの間で要素を交換してから演算し、同じ操作で戻す。
    template<int H>
    __attribute__((target("avx2"), always_inline))
    static void transpose(V& a, V& b) {
        V x = a, y = b;
        if constexpr (H == 4) {
            a = _mm256_permute2x128_si256(x, y, 0x20);
            b = _mm256_permute2x128_si256(x, y, 0x31);
        } else if constexpr (H == 2) {
            a = _mm256_unpacklo_epi64(x, y);
            b = _mm256_unpackhi_epi64(x, y);
        } else if constexpr (H == 1) {
            a = _mm256_blend_epi32(x, _mm256_slli_epi64(y, 32), 0xaa);
            b = _mm256_blend_epi32(y, _mm256_srli_epi64(x, 32), 0x55);
        }
    }
    // x < 4p < 2^32, q = floor(2^32 w / p)。Shoup 乗算により結果は [0,2p)。
    __attribute__((target("avx2"), always_inline))
    static V mul(V x, V w, V q) {
        V even = _mm256_mul_epu32(x, q);
        V odd = _mm256_mul_epu32(_mm256_srli_epi64(x, 32), _mm256_srli_epi64(q, 32));
        V hi = _mm256_blend_epi32(_mm256_srli_epi64(even, 32), odd, 0xaa);
        return _mm256_sub_epi32(_mm256_mullo_epi32(x, w),
                                _mm256_mullo_epi32(hi, _mm256_set1_epi32(mod)));
    }
    template<bool Inv, int H = 8>
    __attribute__((target("avx2"), always_inline))
    static void step(V& a, V& b, V root, V quot) {
        transpose<H>(a, b);
        if constexpr (Inv && H > 1) b = mul(b, root, quot);
        V p2 = _mm256_set1_epi32(2u * mod), sum = _mm256_add_epi32(a, b);
        V diff = _mm256_sub_epi32(a, b);
        a = _mm256_min_epu32(sum, _mm256_sub_epi32(sum, p2));
        b = _mm256_add_epi32(diff, p2);
        if constexpr (Inv || H == 1) b = _mm256_min_epu32(b, diff);
        else b = mul(b, root, quot);
        transpose<H>(a, b);
    }
    template<bool Inv>
    __attribute__((target("avx2"), always_inline))
    void small(Mint* data, int n) const {
        for (int i = 0; i < n; i += 16) {
            V a = get(data + i), b = get(data + i + 8);
            if constexpr (Inv) {
                step<true, 1>(a, b, a, b);
                step<true, 2>(a, b, get(w.data()), get(q.data()));
                step<true, 4>(a, b, get(w.data() + 8), get(q.data() + 8));
            } else {
                step<false, 4>(a, b, get(w.data() + 8), get(q.data() + 8));
                step<false, 2>(a, b, get(w.data()), get(q.data()));
                step<false, 1>(a, b, a, b);
            }
            std::memcpy(static_cast<void*>(data + i), &a, sizeof(V));
            std::memcpy(static_cast<void*>(data + i + 8), &b, sizeof(V));
        }
    }
    template<bool Inv>
    __attribute__((target("avx2")))
    void run(Mint* data, int n) const {
        if constexpr (Inv) small<true>(data, n);
        for (int h = Inv ? 8 : n / 2; 8 <= h && h < n; h = Inv ? h * 2 : h / 2) {
            const unsigned *r = w.data() + h + 8, *z = q.data() + h + 8;
            for (int i = 0; i < n; i += 2 * h) {
                for (int j = 0; j < h; j += 8) {
                    auto dst = data + i + j;
                    V a = get(dst), b = get(dst + h);
                    step<Inv>(a, b, get(r + j), get(z + j));
                    std::memcpy(static_cast<void*>(dst), &a, sizeof(V));
                    std::memcpy(static_cast<void*>(dst + h), &b, sizeof(V));
                }
            }
        }
        if constexpr (!Inv) small<false>(data, n);
        for (int i = 0; i < n; i += 8) {
            V a = get(data + i);
            a = _mm256_min_epu32(a, _mm256_sub_epi32(a, _mm256_set1_epi32(mod)));
            std::memcpy(static_cast<void*>(data + i), &a, sizeof(V));
        }
        // 逆変換も同じ根を使い、最後に出力の添字 k を -k mod n に移す。
        if constexpr (Inv) std::reverse(data + 1, data + n);
    }
#endif
public:
    explicit Ntt(int n) {
#ifdef MKREEM_RECURRENCE_AVX2
        if constexpr (mod >= (1 << 30)) return;
        if (n < 16 || !__builtin_cpu_supports("avx2")) return;
        static_assert(std::is_trivially_copyable_v<Mint> && sizeof(Mint) == 4);
        w.resize(n + 8);
        q.resize(n + 8);
        // h=2,4 の根は 8 レーン分ずつ用意し、以降の先頭位置は h+8。
        for (int h = 2, i = 0; h < n; h *= 2) {
            Mint t = Mint(atcoder::internal::primitive_root<mod>).pow((mod - 1) / (2 * h)), x = 1;
            for (int j = 0; j < std::max(h, 8); ++j, ++i) {
                if ((j & (h - 1)) == 0) x = 1;
                w[i] = x.val();
                q[i] = (std::uint64_t(x.val()) << 32) / mod;
                x *= t;
            }
        }
#else
        (void)n;
#endif
    }
    template<bool Inv = false>
    void transform(Poly& a) const {
#ifdef MKREEM_RECURRENCE_AVX2
        if (a.size() >= 16 && a.size() + 8 <= w.size()) {
            run<Inv>(a.data(), int(a.size()));
            return;
        }
#endif
        if constexpr (atcoder::internal::is_static_modint<Mint>::value) {
            if constexpr (Inv) atcoder::internal::butterfly_inv(a);
            else atcoder::internal::butterfly(a);
        } else {
            // ACL のバタフライは ACL 固有の型だけを受理する。
            using A = atcoder::static_modint<mod>;
            std::vector<A> b(a.size());
            for (std::size_t i = 0; i < a.size(); ++i) b[i] = A::raw(a[i].val());
            if constexpr (Inv) atcoder::internal::butterfly_inv(b);
            else atcoder::internal::butterfly(b);
            for (std::size_t i = 0; i < a.size(); ++i) a[i] = Mint::raw(b[i].val());
        }
    }
};

} // namespace recurrence_detail

#undef MKREEM_RECURRENCE_AVX2
#endif // MKREEM_DETAIL_RECURRENCE_NTT_HPP
