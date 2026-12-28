#ifndef CONVOLUTION_DETAIL_NTT_HPP
#define CONVOLUTION_DETAIL_NTT_HPP

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>
#include <type_traits>
#include <vector>
#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__)) && !defined(CONVOLUTION_PORTABLE)
#include <immintrin.h>
#define CONVOLUTION_AVX2 __attribute__((target("avx2")))
#endif

namespace convolution_detail {
using U = std::uint32_t;
using W = std::uint64_t;

constexpr U power(U x, U e, U p) {
    W y = 1;
    for (; e; e >>= 1) {
        if (e & 1) y = y * x % p;
        x = W(x) * x % p;
    }
    return U(y);
}

constexpr bool prime(U p) {
    if (p % 2 == 0) return p == 2;
    for (U i = 3; i * i <= p; i += 2)
        if (p % i == 0) return false;
    return p > 1;
}

// 2 冪長だけを使うので、平方非剰余なら位数の 2 冪部分が最大になる。
constexpr U generator(U p) {
    for (U g = 2; g < p; ++g)
        if (power(g, (p - 1) / 2, p) == p - 1) return g;
    return 1;
}

// 正変換はビット反転順。逆変換は同じ根を使って添字を反転し、n 倍のまま返す。
template<U P, U G = generator(P), class T = U, bool Simd = true>
class Ntt {
    static U value(T x) {
        if constexpr (std::is_same_v<T, U>) return x;
        else return x.val();
    }
    static T raw(U x) {
        if constexpr (std::is_same_v<T, U>) return x;
        else return T::raw(int(x));
    }

    static constexpr auto rates() {
        std::array<U, 32> rate{};
        U prev = 1;
        for (int i = 0; i < 28 && (P - 1) % (4u << i) == 0; ++i) {
            const U z = power(G, (P - 1) / (4u << i), P);
            rate[i] = W(z) * prev % P;
            prev = W(prev) * power(z, P - 2, P) % P;
        }
        return rate;
    }

    template<bool Inv>
    static void scalar(T* a, int n) {
        // 各ブロックで回転因子は一定。ブロック番号をビット反転した順に更新する。
        static constexpr auto rate = rates();
        for (int h = Inv ? 1 : n / 2; h && h < n; h = Inv ? h * 2 : h / 2) {
            U w = 1;
            for (int i = 0, s = 0; i < n; i += 2 * h, ++s) {
                for (int j = i; j < i + h; ++j) {
                    U x = value(a[j]), y = value(a[j + h]);
                    if constexpr (!Inv) y = W(y) * w % P;
                    U sum = x + y, diff = x + P - y;
                    if (sum >= P) sum -= P;
                    if (diff >= P) diff -= P;
                    a[j] = raw(sum);
                    a[j + h] = raw(Inv ? W(diff) * w % P : diff);
                }
                if (i + 2 * h < n) {
                    int k = 0;
                    while ((s >> k) & 1) ++k;
                    w = W(w) * rate[k] % P;
                }
            }
        }
    }

#ifdef CONVOLUTION_AVX2
    using V = __m256i;
    // 小さい段の根と商は全変換で共用する。大きな段では指数を 256 で分け、
    // 連続する 256 個の根と各ブロックの先頭の根を掛け合わせる。
    static constexpr int limit = 2048, tile = 256;
    struct Roots {
        U w[2 * limit + 8], q[2 * limit + 8];
        U step[32]{};
        Roots() {
            for (int h = 2, k = 1; h <= limit; h *= 2, ++k) {
                step[k] = power(G, (P - 1) / (2 * h), P);
                U x = 1;
                int offset = h == 2 ? 0 : h == 4 ? 8 : h + 8;
                for (int i = 0; i < std::max(8, h); ++i) {
                    w[offset + i] = x;
                    q[offset + i] = (W(x) << 32) / P;
                    x = (i + 1) % h ? W(x) * step[k] % P : 1;
                }
            }
            for (int k = 12; k <= 27; ++k) step[k] = power(G, (P - 1) >> (k + 1), P);
        }
    };

    CONVOLUTION_AVX2 static V get(const void* p) {
        V v;
        std::memcpy(&v, p, sizeof(V));
        return v;
    }
    CONVOLUTION_AVX2 static void put(void* p, V v) {
        std::memcpy(p, &v, sizeof(V));
    }
    // Shoup 乗算。x < 4P < 2^32, q = floor(2^32 w/P) から出力は [0,2P)。
    CONVOLUTION_AVX2 static V mul(V x, V w, V q) {
        V even = _mm256_mul_epu32(x, q);
        V odd = _mm256_mul_epu32(_mm256_srli_epi64(x, 32), _mm256_srli_epi64(q, 32));
        V hi = _mm256_blend_epi32(_mm256_srli_epi64(even, 32), odd, 0xaa);
        return _mm256_sub_epi32(_mm256_mullo_epi32(x, w),
                                _mm256_mullo_epi32(hi, _mm256_set1_epi32(P)));
    }
    template<int H>
    CONVOLUTION_AVX2 static void transpose(V& a, V& b) {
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
    template<bool Inv, int H = 8>
    CONVOLUTION_AVX2 static void step(V& a, V& b, V w, V q) {
        transpose<H>(a, b);
        if constexpr (Inv && H > 1) b = mul(b, w, q);
        V p2 = _mm256_set1_epi32(2 * P), sum = _mm256_add_epi32(a, b);
        V diff = _mm256_sub_epi32(a, b);
        a = _mm256_min_epu32(sum, _mm256_sub_epi32(sum, p2));
        b = _mm256_add_epi32(diff, p2);
        if constexpr (Inv || H == 1) b = _mm256_min_epu32(b, diff);
        else b = mul(b, w, q);
        transpose<H>(a, b);
    }
    template<bool Inv>
    CONVOLUTION_AVX2 static void small(T* a, int n, const Roots& r) {
        for (int i = 0; i < n; i += 16) {
            V x = get(a + i), y = get(a + i + 8);
            if constexpr (Inv) {
                step<true, 1>(x, y, x, y);
                step<true, 2>(x, y, get(r.w), get(r.q));
                step<true, 4>(x, y, get(r.w + 8), get(r.q + 8));
            } else {
                step<false, 4>(x, y, get(r.w + 8), get(r.q + 8));
                step<false, 2>(x, y, get(r.w), get(r.q));
                step<false, 1>(x, y, x, y);
            }
            put(a + i, x);
            put(a + i + 8, y);
        }
    }
    template<bool Inv>
    CONVOLUTION_AVX2 static void large(T* a, int n, int h, U z) {
        U w[tile], q[tile], x = 1;
        for (int j = 0; j < tile; ++j) {
            w[j] = x;
            q[j] = (W(x) << 32) / P;
            x = W(x) * z % P;
        }
        for (int i = 0; i < n; i += 2 * h) {
            U y = 1;
            for (int l = i; l < i + h; l += tile) {
                V wy = _mm256_set1_epi32(y), qy = _mm256_set1_epi32((W(y) << 32) / P);
                for (int j = 0; j < tile; j += 8) {
                    T* p = a + l + j;
                    V u = get(p), v = get(p + h);
                    if constexpr (Inv) v = mul(v, wy, qy);
                    step<Inv>(u, v, get(w + j), get(q + j));
                    if constexpr (!Inv) v = mul(v, wy, qy);
                    put(p, u);
                    put(p + h, v);
                }
                y = W(y) * x % P;
            }
        }
    }
    static const Roots& roots() {
        static const Roots r;
        return r;
    }
    template<bool Inv, bool Lazy>
    CONVOLUTION_AVX2 static void run(T* a, int n) {
        const auto& r = roots();
        // 上位の段だけ配列全体を走査し、残りはキャッシュに収まる単位で完結させる。
        const int block = std::min(n, 2 * limit);
        if constexpr (!Inv)
            for (int h = n / 2; h > limit; h /= 2)
                large<false>(a, n, h, r.step[__builtin_ctz(h)]);
        for (int l = 0; l < n; l += block) {
            if constexpr (Inv) small<true>(a + l, block, r);
            for (int h = Inv ? 8 : block / 2; 8 <= h && h < block; h = Inv ? h * 2 : h / 2) {
                for (int i = l; i < l + block; i += 2 * h) {
                    for (int j = 0; j < h; j += 8) {
                        T* p = a + i + j;
                        V x = get(p), y = get(p + h);
                        step<Inv>(x, y, get(r.w + h + 8 + j), get(r.q + h + 8 + j));
                        put(p, x);
                        put(p + h, y);
                    }
                }
            }
            if constexpr (!Inv) small<false>(a + l, block, r);
        }
        if constexpr (Inv)
            for (int h = 2 * limit; h < n; h *= 2)
                large<true>(a, n, h, r.step[__builtin_ctz(h)]);
        // 畳み込みでは直後の乗算・剰余と正規化を兼ねる。
        if constexpr (Lazy) return;
        for (int i = 0; i < n; i += 8) {
            V v = get(a + i);
            put(a + i, _mm256_min_epu32(v, _mm256_sub_epi32(v, _mm256_set1_epi32(P))));
        }
    }
#endif

public:
    template<bool Inv = false, bool Lazy = false>
    static void transform(std::vector<T>& a) {
        const int n = int(a.size());
        if (n < 2) return;
#ifdef CONVOLUTION_AVX2
        if constexpr (Simd && P < (1u << 30)) {
            static_assert(sizeof(T) == 4 && std::is_trivially_copyable_v<T>);
            if (n >= 16 && __builtin_cpu_supports("avx2")) run<Inv, Lazy>(a.data(), n);
            else scalar<Inv>(a.data(), n);
        } else
#endif
        scalar<Inv>(a.data(), n);
        if constexpr (Inv) std::reverse(a.begin() + 1, a.end());
    }
};

} // namespace convolution_detail
#undef CONVOLUTION_AVX2
#endif // CONVOLUTION_DETAIL_NTT_HPP
