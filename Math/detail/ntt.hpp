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
        explicit Factor(U v = 1) : w(v), q((W(v) << 32) / P) {}
        // 0 < w < P なので floor(2^32 (P-w)/P) は q のビット反転。
        Factor negative() const {
            Factor x;
            x.w = P - w;
            x.q = ~q;
            return x;
        }
    };

    // u, v はそれぞれ偶数・奇数係数の 64 bit 積和 (< 8P^2)。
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
        return _mm256_min_epu32(x, _mm256_sub_epi32(x, _mm256_set1_epi32(2 * P)));
    }

    template<int I>
    CONVOLUTION_AVX2 static void accumulate(V lo, V mid, V hi, const U* y, V prev, V& even, V& odd) {
        V w;
        if constexpr (I <= 4) w = _mm256_alignr_epi8(lo, mid, (4 - I) * 4);
        else w = _mm256_alignr_epi8(mid, hi, (8 - I) * 4);
        V t = _mm256_set1_epi32(y[I]);
        even = _mm256_add_epi64(even, _mm256_mul_epu32(t, w));
        odd = _mm256_add_epi64(odd, _mm256_mul_epu32(t, prev));
        if constexpr (I < 7) accumulate<I + 1>(lo, mid, hi, y, w, even, odd);
    }

    CONVOLUTION_AVX2 static void leaf(U* a, const U* b, Factor f) {
        V p = _mm256_set1_epi32(P);
        V lo = get(a);
        V hi = mul<true>(lo, _mm256_set1_epi32(f.w), _mm256_set1_epi32(f.q));
        hi = _mm256_min_epu32(hi, _mm256_sub_epi32(hi, p));
        // hi の後半と lo の前半をつなぎ、各積に必要な 8 項をレジスタ内でずらす。
        V mid = _mm256_permute2x128_si256(hi, lo, 0x21);
        V t = _mm256_set1_epi32(b[0]);
        V even = _mm256_mul_epu32(t, lo);
        V odd = _mm256_mul_epu32(t, _mm256_srli_epi64(lo, 32));
        accumulate<1>(lo, mid, hi, b, lo, even, odd);
        put(a, reduce(even, odd));
    }

    // 逆変換は [0, 2P) を保つ。正変換は左項だけを縮約し、出力は [0, 4P)。
    CONVOLUTION_AVX2 static void backward(V& a, V& b, V w, V q) {
        V p2 = _mm256_set1_epi32(2 * P);
        V sum = _mm256_add_epi32(a, b);
        b = mul<true>(_mm256_add_epi32(_mm256_sub_epi32(a, b), p2), w, q);
        a = _mm256_min_epu32(sum, _mm256_sub_epi32(sum, p2));
    }
    CONVOLUTION_AVX2 static void forward(V& a, V& b, V w, V q) {
        V p2 = _mm256_set1_epi32(2 * P);
        V x = _mm256_min_epu32(a, _mm256_sub_epi32(a, p2));
        V y = mul<true>(b, w, q);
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

    struct Pair {
        Factor f, g;
    };
    CONVOLUTION_AVX2 static V canonical(V x) {
        x = _mm256_min_epu32(x, _mm256_sub_epi32(x, _mm256_set1_epi32(2 * P)));
        return _mm256_min_epu32(x, _mm256_sub_epi32(x, _mm256_set1_epi32(P)));
    }
    template<bool Inv, bool Canonical = false>
    CONVOLUTION_AVX2 __attribute__((always_inline)) static inline void four(
            U* a, int h, int k, const Pair* r) {
        const Factor t = Inv ? r[k].g : r[k].f;
        const Factor u = Inv ? r[2 * k].g : r[2 * k].f;
        const Factor v = Inv ? r[2 * k + 1].g : r[2 * k + 1].f;
        V w0 = _mm256_set1_epi32(t.w), q0 = _mm256_set1_epi32(t.q);
        V w1 = _mm256_set1_epi32(u.w), q1 = _mm256_set1_epi32(u.q);
        V w2 = _mm256_set1_epi32(v.w), q2 = _mm256_set1_epi32(v.q);
        for (int j = 0; j < h; j += 8) {
            V x = get(a + j), y = get(a + j + h);
            V z = get(a + j + 2 * h), d = get(a + j + 3 * h);
            if constexpr (Inv) {
                backward(x, y, w1, q1);
                backward(z, d, w2, q2);
                backward(x, z, w0, q0);
                backward(y, d, w0, q0);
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
    // 初段の 3 つの係数は 1。上半分が零なら加減算も不要。
    CONVOLUTION_AVX2 static void first(U* a, int h, int size, Factor f) {
        V w = _mm256_set1_epi32(f.w), q = _mm256_set1_epi32(f.q);
        for (int j = 0; j < h; j += 8) {
            V x = get(a + j), y = get(a + j + h);
            V z = x, d = y;
            if (size > 2 * h) {
                z = get(a + j + 2 * h);
                d = get(a + j + 3 * h);
                step<true, 0>(x, z, w, q);
                step<true, 0>(y, d, w, q);
            }
            step<true, 0>(x, y, w, q);
            forward(z, d, w, q);
            put(a + j, x);
            put(a + j + h, y);
            put(a + j + 2 * h, z);
            put(a + j + 3 * h, d);
        }
    }

    CONVOLUTION_AVX2 static void last(U* a, int h, Factor f) {
        // 還元と逆変換の倍率を同時に補正する。n/8 = h/2 は 2^32 の約数。
        const Factor scale(((W(1) << 32) / (h / 2)) % P);
        V w = _mm256_set1_epi32(f.w), q = _mm256_set1_epi32(f.q);
        V s = _mm256_set1_epi32(scale.w), t = _mm256_set1_epi32(scale.q);
        V p = _mm256_set1_epi32(P), p2 = _mm256_set1_epi32(2 * P);
        for (int j = 0; j < h; j += 8) {
            V x = get(a + j), y = get(a + j + h);
            V z = get(a + j + 2 * h), d = get(a + j + 3 * h);
            step<true, 0>(x, y, w, q);
            backward(z, d, w, q);
            V a0 = mul<true>(_mm256_add_epi32(x, z), s, t);
            V a1 = mul<true>(_mm256_add_epi32(y, d), s, t);
            V a2 = mul<true>(_mm256_add_epi32(_mm256_sub_epi32(x, z), p2), s, t);
            V a3 = mul<true>(_mm256_add_epi32(_mm256_sub_epi32(y, d), p2), s, t);
            put(a + j, _mm256_min_epu32(a0, _mm256_sub_epi32(a0, p)));
            put(a + j + h, _mm256_min_epu32(a1, _mm256_sub_epi32(a1, p)));
            put(a + j + 2 * h, _mm256_min_epu32(a2, _mm256_sub_epi32(a2, p)));
            put(a + j + 3 * h, _mm256_min_epu32(a3, _mm256_sub_epi32(a3, p)));
        }
    }
    // 各分割で X^(2h) - w² を X^h ± w に分け、逆順の合成で 2 倍になる。
    CONVOLUTION_AVX2 static void chunks(U* a, U* b, int n, int k, const Pair* r) {
        if (n > 4096) {
            int h = n / 4;
            four<false>(a, h, k, r);
            if (a != b) four<false>(b, h, k, r);
            for (int i = 0; i < 4; ++i) chunks(a + i * h, b + i * h, h, 4 * k + i, r);
            four<true>(a, h, k, r);
            return;
        }
        // log2(n/8) が奇数なら 2 分割を 1 回だけ使う。
        const bool odd = (__builtin_ctz(n) & 1) == 0;
        if (odd) {
            layer<false>(a, n / 2, r[k].f);
            if (a != b) layer<false>(b, n / 2, r[k].f);
        }
        for (int h = n / (odd ? 8 : 4); h > 8; h /= 4) {
            int t = k * (n / (4 * h));
            for (int i = 0; i < n; i += 4 * h, ++t) {
                four<false>(a + i, h, t, r);
                if (a != b) four<false>(b + i, h, t, r);
            }
        }
        // 最終段で係数を [0, P) に戻し、直接積でメモリから 1 項ずつブロードキャストする。
        int p = k * (n / 32);
        for (int i = 0; i < n; i += 32, ++p) {
            if (a != b) four<false, true>(a + i, 8, p, r);
            four<false, true>(b + i, 8, p, r);
        }
        int t = k * (n / 16);
        for (int i = 0; i < n; i += 16, ++t) {
            leaf(a + i, b + i, r[t].f);
            leaf(a + i + 8, b + i + 8, r[t].f.negative());
        }
        p = k * (n / 32);
        for (int i = 0; i < n; i += 32, ++p) four<true>(a + i, 8, p, r);
        for (int h = 32; h <= n / 4; h *= 4) {
            int j = k * (n / (4 * h));
            for (int i = 0; i < n; i += 4 * h, ++j) four<true>(a + i, h, j, r);
        }
        if (odd) layer<true>(a, n / 2, r[k].g);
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
    static bool can_fuse(int n) {
#ifdef CONVOLUTION_AVX2
        if constexpr (Simd && P < (1u << 30)) return n >= 128 && __builtin_cpu_supports("avx2");
#endif
        (void)n;
        return false;
    }
    static void fused(U* a, U* b, int n, int na, int nb) {
#ifdef CONVOLUTION_AVX2
        if constexpr (Simd && P < (1u << 30)) {
            // r[k] はブロック番号 k のビット反転順の根とその逆元。
            static constexpr auto base = [] {
                std::array<U, 28> table{};
                for (int i = 0; i < 28 && (P - 1) % (4u << i) == 0; ++i)
                    table[i] = power(G, (P - 1) / (4u << i), P);
                return table;
            }();
            std::vector<Pair> r(n / 16);
            for (int j = 1, k = 0; j < n / 16; j *= 2, ++k) {
                U z = base[k];
                for (int i = 0; i < j; ++i) {
                    r[i + j].f = Factor(W(r[i].f.w) * z % P);
                    // 反転順の左右対称な 2 根の積は -1。
                    r[2 * j - i - 1].g = r[i + j].f.negative();
                }
            }
            const int h = n / 4;
            first(a, h, na, r[1].f);
            if (a != b) first(b, h, nb, r[1].f);
            for (int i = 0; i < 4; ++i)
                chunks(a + i * h, b + i * h, h, i, r.data());
            last(a, h, r[1].g);
        }
#endif
        (void)a;
        (void)b;
        (void)n;
        (void)na;
        (void)nb;
    }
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
