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
    // Shoup 乗算。x < 2^32, P < 2^30, q = floor(2^32 w/P) から出力は [0,2P)。
    template<bool Uniform = false>
    CONVOLUTION_AVX2 static V mul(V x, V w, V q) {
        V even = _mm256_mul_epu32(x, q);
        V odd = _mm256_mul_epu32(_mm256_srli_epi64(x, 32), Uniform ? q : _mm256_srli_epi64(q, 32));
        V hi = _mm256_blend_epi32(_mm256_shuffle_epi32(even, 0xb1), odd, 0xaa);
        if constexpr (Uniform && (P & 65535u) == 1u) {
            V low = _mm256_sub_epi32(_mm256_mullo_epi32(x, w), hi);
            V high = _mm256_mullo_epi16(hi, _mm256_set1_epi32(P >> 16));
            return _mm256_sub_epi32(low, _mm256_slli_epi32(high, 16));
        }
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
    // H = 0 は並べ替えも回転も要らない初段の和と差。
    template<bool Inv, int H = 8>
    CONVOLUTION_AVX2 static void step(V& a, V& b, V w, V q) {
        transpose<H>(a, b);
        if constexpr (Inv && H > 1) b = mul(b, w, q);
        V p2 = _mm256_set1_epi32(2 * P), sum = _mm256_add_epi32(a, b);
        V diff = _mm256_sub_epi32(a, b);
        a = _mm256_min_epu32(sum, _mm256_sub_epi32(sum, p2));
        b = _mm256_add_epi32(diff, p2);
        if constexpr (Inv || H <= 1) b = _mm256_min_epu32(b, diff);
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
    // 下位 3 段を変換せず X^8 - w の剰余環で直接掛ける。
    struct Factor {
        U w, q;
        Factor() {}  // resize 後に全要素を書き込む。
        explicit Factor(U v) : w(v), q((W(v) << 32) / P) {}
        // 0 < w < P なので floor(2^32 (P-w)/P) は q のビット反転。
        Factor negative() const {
            Factor x;
            x.w = P - w;
            x.q = ~q;
            return x;
        }
    };

    // R = 2^32, c = floor(R² z/P)。表の各 x から w = xz mod P と
    // Q = floor(Rw/P) を同時に作る。各 64 bit の下位が x、上位がその商。
    CONVOLUTION_AVX2 static void extend(Factor* a, int n, U z) {
        static_assert(sizeof(Factor) == 2 * sizeof(U));
        const Factor hi(z), lo((W(z) << 32) % P);
        const V high = _mm256_set1_epi32(hi.q), low = _mm256_set1_epi32(lo.q);
        const V p = _mm256_set1_epi32(P), one = _mm256_set1_epi32(1);
        for (int i = 0; i < n; i += 4) {
            V x = get(a + i);
            // x < R より q = floor(xc/R) mod R は Q または Q-1。
            V q = _mm256_add_epi32(_mm256_mul_epu32(x, high),
                                   _mm256_srli_epi64(_mm256_mul_epu32(x, low), 32));
            // w は非零。t = (q+1)P は Rw の上下 P 未満の範囲にあり、
            // 下位の最上位ビットが 1 なら t < Rw、すなわち q = Q-1。
            V t = _mm256_mul_epu32(_mm256_add_epi32(q, one), p);
            V inc = _mm256_srli_epi32(t, 31);
            V w = _mm256_add_epi32(_mm256_srli_epi64(t, 32), inc);
            q = _mm256_add_epi32(q, inc);
            put(a + i + n, _mm256_blend_epi32(w, _mm256_slli_epi64(q, 32), 0xaa));
        }
    }

    // Shoup 乗算の入力 lo < P より hi < P(1 + P/2^32) < 5P/4。
    // 各積和は 10P^2 未満。還元後に P を足しても 7P/2 未満なので 2P を 1 回引けばよい。
    // Montgomery 還元の 2^-32 は最後に一括して補う。
    CONVOLUTION_AVX2 static V reduce(V u, V v) {
        constexpr U inv = [] {
            U x = 1;
            for (int i = 0; i < 5; ++i) x *= 2u - P * x;
            return x;
        }();
        V p = _mm256_set1_epi32(P), r = _mm256_set1_epi32(inv);
        u = _mm256_sub_epi64(u, _mm256_mul_epu32(_mm256_mul_epu32(u, r), p));
        v = _mm256_sub_epi64(v, _mm256_mul_epu32(_mm256_mul_epu32(v, r), p));
        V x = _mm256_add_epi32(p, _mm256_blend_epi32(_mm256_srli_epi64(u, 32), v, 0xaa));
        // P <= 2^32/9 なら hi < 10P/9、積和 < 9P^2 <= 2^32 P。
        if constexpr (P <= ~U(0) / 9) return x;
        return _mm256_min_epu32(x, _mm256_sub_epi32(x, _mm256_set1_epi32(2 * P)));
    }

    template<int I>
    CONVOLUTION_AVX2 __attribute__((always_inline)) static inline void accumulate(
            V lo, V mid, V hi, const U* y, V prev, V& even, V& odd) {
        V w;
        // 積に使うのは各 64 bit の下位だけ。3, 7 は次の位置の上位から取り出せる。
        if constexpr (I == 3) w = _mm256_srli_epi64(mid, 32);
        else if constexpr (I == 7) w = _mm256_srli_epi64(hi, 32);
        else if constexpr (I == 4) w = mid;
        else if constexpr (I < 4) w = _mm256_alignr_epi8(lo, mid, (4 - I) * 4);
        else w = _mm256_alignr_epi8(mid, hi, (8 - I) * 4);
        V t = _mm256_set1_epi32(y[I]);
        even = _mm256_add_epi64(even, _mm256_mul_epu32(t, w));
        odd = _mm256_add_epi64(odd, _mm256_mul_epu32(t, prev));
        // 積和の再結合で多数の積が一度に生存し、レジスタからあふれるのを防ぐ。
        if constexpr (I == 2 || I == 5) __asm__("" : "+x"(even), "+x"(odd));
        if constexpr (I < 7) accumulate<I + 1>(lo, mid, hi, y, w, even, odd);
    }

    template<bool Tree>
    CONVOLUTION_AVX2 __attribute__((always_inline)) static inline void leaf(
            U* a, const U* b, V w, V q, U* save) {
        V lo = get(a);
        V hi = mul<true>(lo, w, q);
        // hi の後半と lo の前半をつなぎ、各積に必要な 8 項をレジスタ内でずらす。
        V mid = _mm256_permute2x128_si256(hi, lo, 0x21);
        V t = _mm256_set1_epi32(b[0]);
        V even = _mm256_mul_epu32(t, lo);
        V odd = _mm256_mul_epu32(t, _mm256_srli_epi64(lo, 32));
        accumulate<1>(lo, mid, hi, b, lo, even, odd);
        V v = reduce(even, odd);
        put(a, v);
        if constexpr (Tree) {
            const V p = _mm256_set1_epi32(P);
            put(save, _mm256_min_epu32(v, _mm256_sub_epi32(v, p)));
        }
    }

    // 逆変換は [0, 2P) を保つ。正変換は左項だけを縮約し、出力は [0, 4P)。
    template<bool Reverse = false>
    CONVOLUTION_AVX2 static void backward(V& a, V& b, V w, V q) {
        V p2 = _mm256_set1_epi32(2 * P);
        V sum = _mm256_add_epi32(a, b);
        b = mul<true>(_mm256_add_epi32(Reverse ? _mm256_sub_epi32(b, a) : _mm256_sub_epi32(a, b), p2), w, q);
        a = _mm256_min_epu32(sum, _mm256_sub_epi32(sum, p2));
    }
    template<bool Reduced = false>
    CONVOLUTION_AVX2 static void forward(V& a, V& b, V w, V q) {
        V p2 = _mm256_set1_epi32(2 * P);
        V x = Reduced ? a : _mm256_min_epu32(a, _mm256_sub_epi32(a, p2));
        V y = mul<true>(b, w, q);
        // 乗算内の差を後続の和・差に展開すると命令が増えるので、ここで値を確定する。
        __asm__("" : "+x"(y));
        a = _mm256_add_epi32(x, y);
        b = _mm256_add_epi32(_mm256_sub_epi32(x, y), p2);
    }
    template<bool Inv>
    CONVOLUTION_AVX2 static void layer(U* a, int h, Factor f) {
        V w = _mm256_set1_epi32(f.w), q = _mm256_set1_epi32(f.q);
        for (int i = 0; i < h; i += 8) {
            V x = get(a + i), y = get(a + i + h);
            if constexpr (Inv) backward(x, y, w, q);
            else forward(x, y, w, q);
            put(a + i, x);
            put(a + i + h, y);
        }
    }

    // 2^j <= k < 2^(j+1) で、左右対称な根の積は -1。逆変換では差を逆に取る。
    // k=0 の親と子の参照にも対応できるよう、配列の先頭に 2 項を確保する。
    static int mirror(int k) {
        return k ? 3 * (1 << (31 - __builtin_clz(unsigned(k)))) - 1 - k : -1;
    }
    CONVOLUTION_AVX2 static V canonical(V x) {
        x = _mm256_min_epu32(x, _mm256_sub_epi32(x, _mm256_set1_epi32(2 * P)));
        return _mm256_min_epu32(x, _mm256_sub_epi32(x, _mm256_set1_epi32(P)));
    }
#ifdef __AVX512F__
    // 16 項を並列に処理できる段。回転因子は全レーンで共通。
    using Wide = __m512i;
    static Wide multiply_wide(Wide x, Factor f) {
        Wide w = _mm512_set1_epi32(f.w), q = _mm512_set1_epi32(f.q);
        Wide even = _mm512_mul_epu32(x, q);
        Wide odd = _mm512_mul_epu32(_mm512_srli_epi64(x, 32), q);
        Wide hi = _mm512_mask_blend_epi32(0xaaaa, _mm512_srli_epi64(even, 32), odd);
        return _mm512_sub_epi32(_mm512_mullo_epi32(x, w), _mm512_mullo_epi32(hi, _mm512_set1_epi32(P)));
    }
    template<bool Inv>
    static void butterfly_wide(Wide& x, Wide& y, Factor f) {
        const Wide p2 = _mm512_set1_epi32(2 * P);
        if constexpr (Inv) {
            Wide sum = _mm512_add_epi32(x, y);
            y = multiply_wide(_mm512_add_epi32(_mm512_sub_epi32(y, x), p2), f);
            x = _mm512_min_epu32(sum, _mm512_sub_epi32(sum, p2));
        } else {
            x = _mm512_min_epu32(x, _mm512_sub_epi32(x, p2));
            Wide v = multiply_wide(y, f);
            __asm__("" : "+v"(v));
            y = _mm512_add_epi32(_mm512_sub_epi32(x, v), p2);
            x = _mm512_add_epi32(x, v);
        }
    }
    template<bool Inv>
    static void four_wide(U* a, int h, Factor t, Factor u, Factor v) {
        for (int j = 0; j < h; j += 16) {
            Wide x = _mm512_loadu_si512(a + j);
            Wide y = _mm512_loadu_si512(a + h + j);
            Wide z = _mm512_loadu_si512(a + 2 * h + j);
            Wide d = _mm512_loadu_si512(a + 3 * h + j);
            if constexpr (Inv) {
                butterfly_wide<true>(x, y, u);
                butterfly_wide<true>(z, d, v);
                butterfly_wide<true>(x, z, t);
                butterfly_wide<true>(y, d, t);
            } else {
                butterfly_wide<false>(x, z, t);
                butterfly_wide<false>(y, d, t);
                butterfly_wide<false>(x, y, u);
                butterfly_wide<false>(z, d, v);
            }
            _mm512_storeu_si512(a + j, x);
            _mm512_storeu_si512(a + h + j, y);
            _mm512_storeu_si512(a + 2 * h + j, z);
            _mm512_storeu_si512(a + 3 * h + j, d);
        }
    }
#ifdef __AVX512BW__
    // 8 項ずつの正負の剰余を同じベクトルの上下に置く。
    template<int I = 1>
    __attribute__((always_inline)) static inline void add_wide(
            Wide x, Wide m, Wide y, Wide b0, Wide b1, Wide prev, Wide& e, Wide& o) {
        Wide u;
        if constexpr (I == 3) u = _mm512_srli_epi64(m, 32);
        else if constexpr (I == 7) u = _mm512_srli_epi64(y, 32);
        else if constexpr (I == 4) u = m;
        else if constexpr (I < 4) u = _mm512_alignr_epi8(x, m, (4 - I) * 4);
        else u = _mm512_alignr_epi8(m, y, (8 - I) * 4);
        Wide v = _mm512_shuffle_epi32(I < 4 ? b0 : b1, _MM_PERM_ENUM(0x55 * (I & 3)));
        e = _mm512_add_epi64(e, _mm512_mul_epu32(v, u));
        o = _mm512_add_epi64(o, _mm512_mul_epu32(v, prev));
        if constexpr (I < 7) add_wide<I + 1>(x, m, y, b0, b1, u, e, o);
    }
    template<bool Tree>
    __attribute__((always_inline)) static inline void leaves(U* a, const U* b, Factor f, U* save) {
        constexpr U inv = [] {
            U x = 1;
            for (int i = 0; i < 5; ++i) x *= 2u - P * x;
            return x;
        }();
        Wide p = _mm512_set1_epi32(P), r = _mm512_set1_epi32(inv);
        Wide w = _mm512_set1_epi32(f.w), q = _mm512_set1_epi32(f.q);
        w = _mm512_mask_sub_epi32(w, 0xff00, p, w);
        q = _mm512_mask_xor_epi32(q, 0xff00, q, _mm512_set1_epi32(-1));
        Wide x = _mm512_loadu_si512(a), z = _mm512_loadu_si512(b);
        Wide e = _mm512_mul_epu32(x, q), o = _mm512_mul_epu32(_mm512_srli_epi64(x, 32), q);
        Wide h = _mm512_mask_blend_epi32(0xaaaa, _mm512_srli_epi64(e, 32), o);
        Wide y = _mm512_sub_epi32(_mm512_mullo_epi32(x, w), _mm512_mullo_epi32(h, p));
        Wide m = _mm512_permutex2var_epi64(y, _mm512_setr_epi64(2, 3, 8, 9, 6, 7, 12, 13), x);
        Wide b0 = _mm512_shuffle_i32x4(z, z, 0xa0), b1 = _mm512_shuffle_i32x4(z, z, 0xf5);
        Wide v = _mm512_shuffle_epi32(b0, _MM_PERM_ENUM(0));
        e = _mm512_mul_epu32(v, x);
        o = _mm512_mul_epu32(v, _mm512_srli_epi64(x, 32));
        add_wide(x, m, y, b0, b1, x, e, o);
        e = _mm512_sub_epi64(e, _mm512_mul_epu32(_mm512_mul_epu32(e, r), p));
        o = _mm512_sub_epi64(o, _mm512_mul_epu32(_mm512_mul_epu32(o, r), p));
        v = _mm512_add_epi32(p, _mm512_mask_blend_epi32(0xaaaa, _mm512_srli_epi64(e, 32), o));
        if constexpr (P > ~U(0) / 9) v = _mm512_min_epu32(v, _mm512_sub_epi32(v, _mm512_set1_epi32(2 * P)));
        _mm512_storeu_si512(a, v);
        if constexpr (Tree) _mm512_storeu_si512(save, _mm512_min_epu32(v, _mm512_sub_epi32(v, p)));
    }
#endif
#endif
    template<bool Inv, bool Canonical = false>
    CONVOLUTION_AVX2 __attribute__((always_inline)) static inline void four(
            U* a, int h, int k, const Factor* r) {
        const Factor t = r[k];
        const Factor u = r[2 * k + int(Inv)];
        const Factor v = r[2 * k + int(!Inv)];
#ifdef __AVX512F__
        if constexpr (!Canonical) if (h >= 16) return four_wide<Inv>(a, h, t, u, v);
#endif
        V w0 = _mm256_set1_epi32(t.w), q0 = _mm256_set1_epi32(t.q);
        V w1 = _mm256_set1_epi32(u.w), q1 = _mm256_set1_epi32(u.q);
        V w2 = _mm256_set1_epi32(v.w), q2 = _mm256_set1_epi32(v.q);
        for (int j = 0; j < h; j += 8) {
            V x = get(a + j), y = get(a + j + h);
            V z = get(a + j + 2 * h), d = get(a + j + 3 * h);
            if constexpr (Inv) {
                backward<true>(x, y, w1, q1);
                backward<true>(z, d, w2, q2);
                backward<true>(x, z, w0, q0);
                backward<true>(y, d, w0, q0);
            } else {
                forward(x, z, w0, q0);
                forward(y, d, w0, q0);
                forward(x, y, w1, q1);
                forward(z, d, w2, q2);
            }
            if constexpr (Canonical) {
                x = canonical(x);
                y = canonical(y);
                z = canonical(z);
                d = canonical(d);
            }
            put(a + j, x);
            put(a + j + h, y);
            put(a + j + 2 * h, z);
            put(a + j + 3 * h, d);
        }
    }
    // 右側は次段でそのまま Shoup 乗算するため、[0, 4P) のまま渡せる。
    CONVOLUTION_AVX2 static void split(V& a, V& b) {
        const V p2 = _mm256_set1_epi32(2 * P);
        V sum = _mm256_add_epi32(a, b);
        b = _mm256_add_epi32(_mm256_sub_epi32(a, b), p2);
        a = _mm256_min_epu32(sum, _mm256_sub_epi32(sum, p2));
    }
    template<bool Raw, class S>
    CONVOLUTION_AVX2 static V input(const S* a) {
        V x = get(a);
        if constexpr (Raw) {
            if constexpr (~U(0) / P >= 16) return scale(x, 1);
            if constexpr (~U(0) / P >= 8)
                x = _mm256_min_epu32(x, _mm256_sub_epi32(x, _mm256_set1_epi32(8 * P)));
            if constexpr (~U(0) / P >= 4)
                x = _mm256_min_epu32(x, _mm256_sub_epi32(x, _mm256_set1_epi32(4 * P)));
            x = _mm256_min_epu32(x, _mm256_sub_epi32(x, _mm256_set1_epi32(2 * P)));
        }
        return x;
    }
    // 8 分割の先頭で上半分が全て 0 なら、最初の 2 分割の両側は同じ。
    // 4 本を 1 回読み、回転因子だけが異なる 2 組の 4 分割を同時に作る。
    template<bool Raw, bool OddOnly = false, class S>
    CONVOLUTION_AVX2 static void first_eight(U* dst, const S* a, int h, const Factor* r) {
        const V zero = _mm256_setzero_si256();
        const V w = _mm256_set1_epi32(r[1].w), q = _mm256_set1_epi32(r[1].q);
        const V w2 = _mm256_set1_epi32(r[2].w), q2 = _mm256_set1_epi32(r[2].q);
        const V w3 = _mm256_set1_epi32(r[3].w), q3 = _mm256_set1_epi32(r[3].q);
        for (int j = 0; j < h; j += 8) {
            V x = input<Raw>(a + j), y = input<Raw>(a + j + h);
            V z = input<Raw>(a + j + 2 * h), d = input<Raw>(a + j + 3 * h);
            if constexpr (!OddOnly) {
                V s = x, t = y, u = z, v = d;
                step<true, 0>(s, u, zero, zero);
                split(t, v);
                step<true, 0>(s, t, zero, zero);
                forward<true>(u, v, w, q);
                put(dst + j, s);
                put(dst + j + h, t);
                put(dst + j + 2 * h, u);
                put(dst + j + 3 * h, v);
            }
            forward<true>(x, z, w, q);
            forward<true>(y, d, w, q);
            forward(x, y, w2, q2);
            forward(z, d, w3, q3);
            put(dst + j + 4 * h, x);
            put(dst + j + 5 * h, y);
            put(dst + j + 6 * h, z);
            put(dst + j + 7 * h, d);
        }
    }

    CONVOLUTION_AVX2 static void finish(U* a, int h, V x, V y, V w, V q) {
        const V p = _mm256_set1_epi32(P), p2 = _mm256_set1_epi32(2 * P);
        V u = mul<true>(_mm256_add_epi32(x, y), w, q);
        V v = mul<true>(_mm256_add_epi32(_mm256_sub_epi32(x, y), p2), w, q);
        put(a, _mm256_min_epu32(u, _mm256_sub_epi32(u, p)));
        put(a + h, _mm256_min_epu32(v, _mm256_sub_epi32(v, p)));
    }
    template<bool Low = false>
    CONVOLUTION_AVX2 static void store_pair(U* a, int h, V x, V y) {
        const V p = _mm256_set1_epi32(P);
        x = _mm256_min_epu32(x, _mm256_sub_epi32(x, p));
        y = _mm256_min_epu32(y, _mm256_sub_epi32(y, p));
        V sum = _mm256_add_epi32(x, y), diff = _mm256_sub_epi32(x, y);
        put(a, _mm256_min_epu32(sum, _mm256_sub_epi32(sum, p)));
        if constexpr (!Low) put(a + h, _mm256_min_epu32(diff, _mm256_add_epi32(diff, p)));
    }
    // x, y は [0, 2P)。和と差に別々の係数を掛け、正規化を同時に済ませる。
    template<bool Rev>
    CONVOLUTION_AVX2 static void scaled_pair(V& x, V& y, V sw, V sq, V w, V q) {
        const V p2 = _mm256_set1_epi32(2 * P);
        V sum = _mm256_add_epi32(x, y);
        V diff = Rev ? _mm256_sub_epi32(y, x) : _mm256_sub_epi32(x, y);
        x = mul<true>(sum, sw, sq);
        y = mul<true>(_mm256_add_epi32(diff, p2), w, q);
    }
    // 逆数の連続する 2 積では縮約をまとめ、最後に負号まで吸収する。
    template<bool Correction>
    static Factor normalization(int n) {
        U s = ((W(1) << 32) / n) % P;
        if constexpr (Correction) s = P - W(s) * s % P;
        return Factor(s);
    }
    // 終段の 8 本にそれぞれ 1 回だけ s を掛けるよう、回転因子に s を組み込む。
    template<bool Low, bool Correction>
    CONVOLUTION_AVX2 static void last_eight(U* a, int h, const Factor* r) {
        const Factor s = normalization<Correction>(h), ws(W(s.w) * r[1].w % P);
        const V sw = _mm256_set1_epi32(s.w), sq = _mm256_set1_epi32(s.q);
        const V w = _mm256_set1_epi32(ws.w), q = _mm256_set1_epi32(ws.q);
        // A = r[3], B = r[2] とすると A = r[1]B, r[1]A = -B。
        // 奇数側の 2 本は -s(Av + Be), -s(Bv + Ae)。
        // v±e に -s(A±B)/2 を掛けた後、もう一度和と差を取る。
        const U half = W(s.w) * (P / 2) % P;
        const Factor f2(W(half) * (r[3].w + r[2].w) % P);
        const Factor f3(W(half) * (r[3].w + P - r[2].w) % P);
        const V w2 = _mm256_set1_epi32(f2.w), q2 = _mm256_set1_epi32(f2.q);
        const V w3 = _mm256_set1_epi32(f3.w), q3 = _mm256_set1_epi32(f3.q);
        for (int j = 0; j < h; j += 8) {
            V x = get(a + j), y = get(a + j + h);
            V z = get(a + j + 2 * h), d = get(a + j + 3 * h);
            V u = get(a + j + 4 * h), v = get(a + j + 5 * h);
            V t = get(a + j + 6 * h), e = get(a + j + 7 * h);
            split(x, y);
            backward<true>(z, d, w, q);
            step<true, 0>(u, v, w2, q2);
            step<true, 0>(t, e, w3, q3);
            scaled_pair<false>(x, z, sw, sq, sw, sq);
            scaled_pair<true>(u, t, sw, sq, w, q);
            store_pair<Low>(a + j, 4 * h, x, u);
            store_pair<Low>(a + j + 2 * h, 4 * h, z, t);
            y = mul<true>(y, sw, sq);
            step<true, 0>(y, d, w, q);
            scaled_pair<false>(v, e, w2, q2, w3, q3);
            step<true, 0>(v, e, w2, q2);
            store_pair<Low>(a + j + h, 4 * h, y, v);
            store_pair<Low>(a + j + 3 * h, 4 * h, d, e);
        }
    }
    // 初段の 3 つの係数は 1。上半分が零なら最初の加減算を省き、
    // 入力を 2 本だけ読む。生の uint32_t もここで縮約できる。
    template<bool Half = false, bool Raw = false, class S = U>
    CONVOLUTION_AVX2 static void first(U* dst, const S* a, int h, Factor f, int tail = -1) {
        V w = _mm256_set1_epi32(f.w), q = _mm256_set1_epi32(f.q);
        for (int j = 0; j < h; j += 8) {
            V x = input<Raw>(a + j), y = input<Raw>(a + j + h);
            V z = x, d = y;
            if constexpr (!Half) {
                z = input<Raw>(a + j + 2 * h);
                // 最後の区間が短いときも、範囲外を読まずに 0 を補える。
                if constexpr (Raw) d = input<true>(a + j + 3 * h);
                else if (tail < 0 || j + 8 <= tail) d = get(a + j + 3 * h);
                else {
                    d = _mm256_setzero_si256();
                    if (j < tail) std::memcpy(&d, a + j + 3 * h, (tail - j) * sizeof(S));
                }
                step<true, 0>(x, z, w, q);
                split(y, d);
            }
            step<true, 0>(x, y, w, q);
            forward<true>(z, d, w, q);
            put(dst + j, x);
            put(dst + j + h, y);
            put(dst + j + 2 * h, z);
            put(dst + j + 3 * h, d);
        }
    }

    template<bool Final, bool High = false, bool Low = false, bool Correction = false>
    CONVOLUTION_AVX2 static void merge_zero(U* a, int h, Factor f) {
        // Montgomery 還元と逆変換の倍率を同時に補正する。n/8 = h/2 は 2^32 の約数。
        const Factor scale = normalization<Correction>(h / 2);
        V s = _mm256_set1_epi32(scale.w), t = _mm256_set1_epi32(scale.q);
        if constexpr (Final) f = Factor(W(scale.w) * f.w % P);
        V w = _mm256_set1_epi32(f.w), q = _mm256_set1_epi32(f.q);
        for (int j = 0; j < h; j += 8) {
            V x = get(a + j), y = get(a + j + h);
            V z = get(a + j + 2 * h), d = get(a + j + 3 * h);
            if constexpr (Final) split(x, y);
            else step<true, 0>(x, y, w, q);
            backward(z, d, w, q);
            if constexpr (!Final && High) {
                // 次の正変換は [0,2P) を許す。縮約と正規化は 2 回目の積に延期する。
                step<true, 0>(x, z, w, q);
                step<true, 0>(y, d, w, q);
                put(a + j, z);
                put(a + j + h, d);
            } else if constexpr (Low) {
                V u = mul<true>(_mm256_add_epi32(x, z), s, t);
                V p = _mm256_set1_epi32(P);
                put(a + j, _mm256_min_epu32(u, _mm256_sub_epi32(u, p)));
                put(a + j + h, canonical(_mm256_add_epi32(mul<true>(y, s, t), d)));
            } else if constexpr (High) {
                // 中間積は上半分の差だけを取り、次の積の入力位置に直接置く。
                V p2 = _mm256_set1_epi32(2 * P);
                x = _mm256_add_epi32(_mm256_sub_epi32(x, z), p2);
                y = _mm256_add_epi32(_mm256_sub_epi32(mul<true>(y, s, t), d), p2);
                V u = mul<true>(x, s, t), p = _mm256_set1_epi32(P);
                put(a + j, _mm256_min_epu32(u, _mm256_sub_epi32(u, p)));
                put(a + j + h, canonical(y));
            } else if constexpr (Final) {
                finish(a + j, 2 * h, x, z, s, t);
                store_pair(a + j + h, 2 * h, mul<true>(y, s, t), d);
            } else {
                step<true, 0>(x, z, w, q);
                step<true, 0>(y, d, w, q);
                put(a + j, x);
                put(a + j + h, y);
                put(a + j + 2 * h, z);
                put(a + j + 3 * h, d);
            }
        }
    }
    // 各分割で X^(2h) - w² を X^h ± w に分け、逆順の合成で 2 倍になる。
    template<bool Reuse, bool Tree = false, bool Cached = false>
    CONVOLUTION_AVX2 static void chunks(U* a, U* b, int n, int k, const Factor* r, U* save = nullptr) {
        if (n > 4096) {
            int h = n / 4;
            if constexpr (!Cached) {
                if (k == 0) {
                    first(a, a, h, r[1]);
                    if (!Reuse && a != b) first(b, b, h, r[1]);
                } else {
                    four<false>(a, h, k, r);
                    if (!Reuse && a != b) four<false>(b, h, k, r);
                }
            }
            for (int i = 0; i < 4; ++i)
                chunks<Reuse, Tree, Cached>(a + i * h, b + i * h, h, 4 * k + i, r, Tree ? save + i * h : nullptr);
            if (k == 0) merge_zero<false>(a, h, r[1].negative());
            else four<true>(a, h, mirror(k), r);
            return;
        }
        // log2(n/8) が奇数なら 2 分割を 1 回だけ使う。
        const bool odd = (__builtin_ctz(n) & 1) == 0;
        if constexpr (!Cached) {
            if (odd) {
                layer<false>(a, n / 2, r[k]);
                if (!Reuse && a != b) layer<false>(b, n / 2, r[k]);
            }
            for (int h = n / (odd ? 8 : 4); h > 8; h /= 4) {
                int t = k * (n / (4 * h));
                for (int i = 0; i < n; i += 4 * h, ++t) {
                    four<false>(a + i, h, t, r);
                    if (!Reuse && a != b) four<false>(b + i, h, t, r);
                }
            }
            // 最終段で係数を [0, P) に戻し、直接積でメモリから 1 項ずつブロードキャストする。
            int p = k * (n / 32);
            for (int i = 0; i < n; i += 32, ++p) {
                if (a != b) four<false, true>(a + i, 8, p, r);
                if constexpr (!Reuse) four<false, true>(b + i, 8, p, r);
            }
        }
        int t = k * (n / 16);
        for (int i = 0; i < n; i += 16, ++t) {
#if defined(__AVX512F__) && defined(__AVX512BW__)
            leaves<Tree>(a + i, b + i, r[t], Tree ? save + i : nullptr);
#else
            V w = _mm256_set1_epi32(r[t].w), q = _mm256_set1_epi32(r[t].q);
            leaf<Tree>(a + i, b + i, w, q, Tree ? save + i : nullptr);
            // 対になる根 P-w とその商はブロードキャスト後に作る。
            leaf<Tree>(a + i + 8, b + i + 8, _mm256_sub_epi32(_mm256_set1_epi32(P), w),
                 _mm256_xor_si256(_mm256_set1_epi32(-1), q), Tree ? save + i + 8 : nullptr);
#endif
        }
        int p = k * (n / 32);
        for (int i = 0; i < n; i += 32, ++p) four<true>(a + i, 8, mirror(p), r);
        for (int h = 32; h <= n / 4; h *= 4) {
            int j = k * (n / (4 * h));
            for (int i = 0; i < n; i += 4 * h, ++j) four<true>(a + i, h, mirror(j), r);
        }
        if (odd) layer<true>(a, n / 2, r[mirror(k)].negative());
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
#ifdef CONVOLUTION_AVX2
    CONVOLUTION_AVX2 static V scale(V x, U w) {
        return mul<true>(x, _mm256_set1_epi32(w), _mm256_set1_epi32((W(w) << 32) / P));
    }
#endif
    // n は変換長 (2 冪)。上半分が 0 で、3 段の後を 4 分割だけで処理できる場合。
    static bool eight(int n, int size) {
        return size <= n / 2 && (n & 0x55555555);
    }
    static bool can_fuse(int n) {
#ifdef CONVOLUTION_AVX2
        if constexpr (Simd && P < (1u << 30)) return n >= 128 && __builtin_cpu_supports("avx2");
#endif
        (void)n;
        return false;
    }
#ifdef CONVOLUTION_AVX2
    static std::vector<Factor>& factor_storage() {
        static thread_local std::vector<Factor> saved;
        return saved;
    }
    static Factor* factors(int n, std::vector<Factor>& temp) {
        // r[k] はブロック番号 k のビット反転順の根。
        static constexpr auto base = [] {
            std::array<U, 28> table{};
            for (int i = 0; i < 28 && (P - 1) % (4u << i) == 0; ++i)
                table[i] = power(G, (P - 1) / (4u << i), P);
            return table;
        }();
        // 根の順序は変換長によらない。法・スレッドごとに約 512 KiB まで再利用。
        auto& storage = n <= (1 << 20) ? factor_storage() : temp;
        const int start = std::max(1, int(storage.size()) - 2);
        if (start < n / 16) storage.resize(n / 16 + 2);
        Factor* r = storage.data() + 2;
        if (start == 1) r[0] = Factor(1);
        for (int j = start, k = __builtin_ctz(start); j < n / 16; j *= 2, ++k) {
            U z = base[k];
            if (j >= 16) extend(r, j, z);
            else {
                for (int i = 0; i < j; ++i) r[i + j] = Factor(W(r[i].w) * z % P);
            }
        }
        r[-1] = Factor(P - 1);
        r[-2] = r[1];
        return r;
    }
    // 次の段の前半は今回と同じ評価点。正変換を繰り返さないよう葉の積を残す。
    CONVOLUTION_AVX2 static void join_tree(U* a, int d) {
        const Factor s(P - (P - 1) / (d / 4));
        V sw = _mm256_set1_epi32(s.w), sq = _mm256_set1_epi32(s.q);
        for (int i = 0; i < d; i += 8)
            finish(a + i, d, get(a + d + 1 + i), get(a + i), sw, sq);
    }
#endif
    // a は 2*z+1 項、b は z+1 項以上で重ならない。z >= 128。
    static void tree_product(U* a, U* b, int z, int n, int m, bool cached) {
#ifdef CONVOLUTION_AVX2
        const int d = z / 2;
        std::vector<Factor> temp;
        auto r = factors(z, temp);
        constexpr U inv_r = power((W(1) << 32) % P, P - 2, P);
        const U top = n + m - 1 > z ? W(a[d]) * b[d] % P * inv_r % P : 0;
        // x^z - 1 を x^d - 1 と x^d + 1 に分け、最高次の符号だけを変える。
        auto prepare = [&](U* v, int len) {
            U hi = len > d ? v[d] : 0;
            if (len < d) std::fill(v + len, v + d, 0u);
            if (!cached) {
                std::copy_n(v, d, v + d + 1);
                U t = v[0] + hi;
                v[d + 1] = t >= P ? t - P : t;
            }
            v[0] = (v[0] < hi ? v[0] + P : v[0]) - hi;
        };
        prepare(a, n);
        prepare(b, m);
        if (cached)
            chunks<false, true, true>(a + d + 1, b + d + 1, d, 0, r, a + z + 1);
        else
            chunks<false, true>(a + d + 1, b + d + 1, d, 0, r, a + z + 1);
        chunks<false, true>(a, b, d, 1, r, a + z + 1 + d);
        join_tree(a, d);
        a[z] = top;
        a[0] = (a[0] < top ? a[0] + P : a[0]) - top;
#else
        (void)a;
        (void)b;
        (void)z;
        (void)n;
        (void)m;
        (void)cached;
#endif
    }
    // 両方とも長さ m の正変換が残っているときの巡回積。b の変換は保持する。
    static void cached_cyclic(U* a, U* b, int m) {
#ifdef CONVOLUTION_AVX2
        std::vector<Factor> temp;
        auto r = factors(m, temp);
        const int h = m / 4;
        for (int i = 0; i < 4; ++i) chunks<true, false, true>(a + i * h, b + i * h, h, i, r);
        merge_zero<true>(a, h, r[1].negative());
#else
        (void)a;
        (void)b;
        (void)m;
#endif
    }
    // b の前半に長さ m の正変換がある。後半だけを元の係数から補う。
    template<class S>
    static void doubled_low(U* a, U* b, int m, const S* src) {
#ifdef CONVOLUTION_AVX2
        std::vector<Factor> temp;
        auto r = factors(2 * m, temp);
        const int h = m / 4;
        first_eight<false>(a, a, h, r);
        if (src) first_eight<false, true>(b, src, h, r);
        else first_eight<false, true>(b, b + m, h, r);
        for (int i = 0; i < 4; ++i) chunks<true>(a + i * h, b + i * h, h, i, r);
        for (int i = 4; i < 8; ++i) chunks<false>(a + i * h, b + i * h, h, i, r);
        last_eight<true, false>(a, h, r);
#else
        (void)a;
        (void)b;
        (void)m;
        (void)src;
#endif
    }
    // b は積の後に正変換が残る。Reuse なら同じ長さの変換済みの b を渡す。
    // High なら上半分、Low なら下半分を a[0..n/2) に返す。
    // Correction は同じ長さの High, Low の順で連続して呼び、最後にまとめて負号を掛ける。
    template<bool Reuse = false, bool High = false, bool Low = false, class S = U, bool Correction = false>
    static void fused(U* a, U* b, int n, int na, int nb,
                      const S* src_a = nullptr, const S* src_b = nullptr) {
        static_assert(!(High && Low) && (!Correction || High || Low));
#ifdef CONVOLUTION_AVX2
        if constexpr (Simd && P < (1u << 30)) {
            static_assert(sizeof(S) == sizeof(U) && std::is_trivially_copyable_v<S>);
            constexpr bool raw = std::is_same_v<U, S>;
            std::vector<Factor> temp;
            Factor* r = factors(n, temp);
            if (!High && eight(n, Reuse ? na : std::max(na, nb))) {
                const int h = n / 8;
                if (src_a) first_eight<raw>(a, src_a, h, r);
                else first_eight<false>(a, a, h, r);
                if (!Reuse && a != b) {
                    if (src_b) first_eight<raw>(b, src_b, h, r);
                    else first_eight<false>(b, b, h, r);
                }
                for (int i = 0; i < 8; ++i)
                    chunks<Reuse>(a + i * h, b + i * h, h, i, r);
                last_eight<Low, Correction>(a, h, r);
                return;
            }
            const int h = n / 4;
            auto begin = [&](U* dst, const S* src, int size) {
                if (src && size > 2 * h) first<false, raw>(dst, src, h, r[1], size - 3 * h);
                else if (src) first<true, raw>(dst, src, h, r[1]);
                else if (size <= 2 * h) first<true>(dst, dst, h, r[1]);
                else first(dst, dst, h, r[1]);
            };
            begin(a, src_a, na);
            if (!Reuse && a != b) begin(b, src_b, nb);
            for (int i = 0; i < 4; ++i)
                chunks<Reuse>(a + i * h, b + i * h, h, i, r);
            merge_zero<!(Correction && High), High, Low, Correction && Low>(a, h, r[1].negative());
        }
#endif
        (void)a;
        (void)b;
        (void)n;
        (void)na;
        (void)nb;
        (void)src_a;
        (void)src_b;
    }
    template<bool Inv = false, bool Lazy = false>
    static void transform(T* a, int n) {
        if (n < 2) return;
#ifdef CONVOLUTION_AVX2
        if constexpr (Simd && P < (1u << 30)) {
            static_assert(sizeof(T) == 4 && std::is_trivially_copyable_v<T>);
            if (n >= 16 && __builtin_cpu_supports("avx2")) run<Inv, Lazy>(a, n);
            else scalar<Inv>(a, n);
        } else
#endif
        scalar<Inv>(a, n);
        if constexpr (Inv) std::reverse(a + 1, a + n);
    }
    template<bool Inv = false, bool Lazy = false>
    static void transform(std::vector<T>& a) {
        transform<Inv, Lazy>(a.data(), int(a.size()));
    }
};

} // namespace convolution_detail
#undef CONVOLUTION_AVX2
#endif // CONVOLUTION_DETAIL_NTT_HPP
