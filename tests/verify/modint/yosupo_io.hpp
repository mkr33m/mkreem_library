#ifndef MODINT_YOSUPO_IO_HPP
#define MODINT_YOSUPO_IO_HPP

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <utility>
#include <vector>
#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__)) && !defined(MODINT_PORTABLE)
#include <immintrin.h>
#endif

// 非負の int と空白だけの入力、および剰余の出力用。
namespace io {

struct Input {
    char buf[1 << 16];
    int pos = 0, end = 0;

    int read() {
        for (;;) {
            if (end - pos < 11) {
                end -= pos;
                std::memmove(buf, buf + pos, end);
                pos = 0;
                end += std::fread(buf + end, 1, sizeof(buf) - 1 - end, stdin);
                buf[end] = 0;
            }
            if (pos == end) return 0;
            if (buf[pos] > ' ') break;
            ++pos;
        }
        int x = buf[pos++] - '0';
        while (buf[pos] >= '0') x = x * 10 + (buf[pos++] - '0');
        if (pos < end) ++pos;
        return x;
    }

    // a.size() 個の非負整数対（各 7 桁以内）を読む。
    void queries(std::vector<std::pair<int, int>>& a) {
#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__)) && !defined(MODINT_PORTABLE)
        if (a.size() >= 16 && __builtin_cpu_supports("avx2")) return queries_fast(a);
#endif
        for (auto& q : a) q = {read(), read()};
    }
#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__)) && !defined(MODINT_PORTABLE)
    __attribute__((target("avx2")))
    void queries_fast(std::vector<std::pair<int, int>>& a) {
        // 区切りの位置 x, y が決まると 8 桁ずつ右寄せするマスクが決まる。
        struct Masks {
            alignas(16) signed char v[8][16][16]{}, short_v[4][16]{};
            constexpr Masks() {
                for (int x = 1; x <= 7; ++x) for (int y = x + 2; y <= x + 8; ++y) {
                    for (int j = 0; j < 8; ++j) {
                        v[x][y][j] = x + j - 8;
                        v[x][y][j + 8] = y + j - 8 > x ? y + j - 8 : -1;
                    }
                }
                for (int d = 1; d <= 3; ++d) for (int j = 0; j < 16; ++j) {
                    int t = j % 4 + d - 4;
                    short_v[d][j] = t < 0 ? -1 : j / 4 * (d + 1) + t;
                }
            }
        };
        static constexpr Masks masks{};
        std::size_t i = 0;
        while (i < a.size()) {
            if (a.size() - i < 4 || end - pos < 32) {
                a[i++] = {read(), read()};
                continue;
            }
            const char* p = buf + pos;
            auto v = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(p));
            v = _mm256_sub_epi8(v, _mm256_set1_epi8('0'));
            const unsigned mask = _mm256_movemask_epi8(v);
            if (mask == 0xaaaaaaaau || mask == 0x88888888u || (mask & 0xffffff) == 0x924924) {
                // 1, 2, 3 桁が 8 個並ぶときは区切り位置を使わずに直接変換。
                const int d = __builtin_ctz(mask);
                auto hi = _mm_loadu_si128(reinterpret_cast<const __m128i*>(p + 4 * (d + 1)));
                v = _mm256_inserti128_si256(v, _mm_sub_epi8(hi, _mm_set1_epi8('0')), 1);
                auto index = _mm_load_si128(reinterpret_cast<const __m128i*>(masks.short_v[d]));
                v = _mm256_shuffle_epi8(v, _mm256_broadcastsi128_si256(index));
                v = _mm256_maddubs_epi16(v, _mm256_set1_epi16(0x010a));
                v = _mm256_madd_epi16(v, _mm256_set1_epi32(0x00010064));
                int out[8];
                _mm256_storeu_si256(reinterpret_cast<__m256i*>(out), v);
                for (int j = 0; j < 4; ++j) a[i++] = {out[2 * j], out[2 * j + 1]};
                pos += 8 * (d + 1);
                continue;
            }
            // 先頭や連続する空白は通常の read() に任せる。
            const unsigned spaces = mask & ((mask << 1) | 1u);
            const unsigned b = mask & (mask - 1), c = b & (b - 1), d = c & (c - 1);
            if (!d || (spaces & (d ^ (d - 1)))) {
                a[i++] = {read(), read()};
                continue;
            }
            const int x = __builtin_ctz(mask), y = __builtin_ctz(b);
            const int z = __builtin_ctz(c), w = __builtin_ctz(d);
            if ((x | (y - x - 1) | (z - y - 1) | (w - z - 1)) >= 8) {
                a[i++] = {read(), read()};
                continue;
            }
            auto left = _mm_load_si128(reinterpret_cast<const __m128i*>(masks.v[x][y]));
            auto right = _mm_load_si128(reinterpret_cast<const __m128i*>(masks.v[z - y - 1][w - y - 1]));
            auto index = _mm256_inserti128_si256(_mm256_castsi128_si256(left), right, 1);
            auto tail = _mm_loadu_si128(reinterpret_cast<const __m128i*>(p + y + 1));
            v = _mm256_inserti128_si256(v, _mm_sub_epi8(tail, _mm_set1_epi8('0')), 1);
            v = _mm256_shuffle_epi8(v, index);
            v = _mm256_maddubs_epi16(v, _mm256_set1_epi16(0x010a));
            v = _mm256_madd_epi16(v, _mm256_set1_epi32(0x00010064));
            auto digits = _mm_packs_epi32(_mm256_castsi256_si128(v), _mm256_extracti128_si256(v, 1));
            auto values = _mm_madd_epi16(digits, _mm_set1_epi32(65536 + 10000));
            a[i] = {_mm_cvtsi128_si32(values), _mm_extract_epi32(values, 1)};
            a[i + 1] = {_mm_extract_epi32(values, 2), _mm_extract_epi32(values, 3)};
            i += 2;
            pos += w + 1;
        }
    }
#endif
};

struct Output {
    char buf[1 << 16], digits[40000];
    int pos = 0;

    Output() {
        for (int i = 0; i < 10000; ++i) {
            digits[4 * i] = char('0' + i / 1000);
            digits[4 * i + 1] = char('0' + i / 100 % 10);
            digits[4 * i + 2] = char('0' + i / 10 % 10);
            digits[4 * i + 3] = char('0' + i % 10);
        }
    }
    void flush() {
        std::fwrite(buf, 1, pos, stdout);
        pos = 0;
    }
    ~Output() { flush(); }

    void first(unsigned x) {
        const int skip = (x < 1000) + (x < 100) + (x < 10);
        std::memcpy(buf + pos, digits + 4 * x + skip, 4);
        pos += 4 - skip;
    }
    void write(unsigned x, char sep = '\n') {
        if (pos + 11 > int(sizeof(buf))) flush();
        if (x >= 10000000) {
            // 8～10 桁のとき下位 8 桁を 4 桁ずつ書く。
            const unsigned top = x / 100000000;
            buf[pos] = char('0' + top / 10);
            pos += top >= 10;
            buf[pos] = char('0' + top % 10);
            pos += top != 0;
            std::memcpy(buf + pos, digits + 4 * (x / 10000 % 10000), 4);
            std::memcpy(buf + pos + 4, digits + 4 * (x % 10000), 4);
            pos += 8;
        } else if (x >= 10000) {
            first(x / 10000);
            std::memcpy(buf + pos, digits + 4 * (x % 10000), 4);
            pos += 4;
        } else {
            first(x);
        }
        buf[pos++] = sep;
    }

#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__)) && !defined(MODINT_PORTABLE)
    // x < 10^9。4 桁の組を 2 桁ずつに分解して ASCII に変換する。
    __attribute__((target("avx2"), always_inline))
    static inline __m256i eight(__m256i x) {
        // 0 <= x < 10^9。q = x / 10^4、h = x / 10^8。
        auto q = _mm256_srli_epi64(_mm256_mul_epu32(x, _mm256_set1_epi32(3518437209U)), 45);
        auto h = _mm256_srli_epi64(_mm256_mul_epu32(x, _mm256_set1_epi32(1441151881)), 57);
        auto u = _mm256_or_si256(_mm256_slli_epi64(x, 32), q);
        auto v = _mm256_or_si256(_mm256_slli_epi64(q, 32), h);
        auto g = _mm256_sub_epi32(u, _mm256_mullo_epi32(v, _mm256_set1_epi32(10000)));
        // 各 4 桁の値から /100 と %100、その後 /10 と %10 を取り出す。
        auto a = _mm256_srli_epi16(_mm256_mulhi_epu16(g, _mm256_set1_epi16(5243)), 3);
        // a + ((g - 100a) << 16) を 32 bit の乗算と加算でまとめて作る。
        auto c = _mm256_add_epi32(_mm256_slli_epi32(g, 16),
            _mm256_mullo_epi32(a, _mm256_set1_epi32(1 - (100 << 16))));
        auto t = _mm256_mulhi_epu16(c, _mm256_set1_epi16(6554));
        return _mm256_add_epi16(_mm256_set1_epi16(0x3030),
            _mm256_add_epi16(_mm256_slli_epi16(c, 8), _mm256_mullo_epi16(t, _mm256_set1_epi16(-2559))));
    }

    template<class Mint>
    __attribute__((target("avx2")))
    void write_spaces(const std::vector<Mint>& a) {
        const int n = int(a.size());
        for (int i = 0; i < n;) {
            const int end = i + std::min(1024, n - i);
            if (pos + 11 * (end - i) > int(sizeof(buf))) flush();
            char* p = buf + pos;
            for (; end - i >= 4; i += 4) {
                unsigned v[4];
                for (int j = 0; j < 4; ++j) v[j] = a[i + j].val();
                __m128i x;
                std::memcpy(&x, v, 16);
                if (_mm_testz_si128(x, x)) {
                    std::memcpy(p, "0 0 0 0 ", 8);
                    p += 8;
                    continue;
                }
                const auto bytes = eight(_mm256_cvtepu32_epi64(x));
                unsigned long long packed[4];
                std::memcpy(packed, &bytes, 32);
                #pragma GCC unroll 4
                for (int j = 0; j < 4; ++j) {
                    const unsigned y = v[j];
                    if (y < 10000000) {
                        if (y == 0) {
                            std::memcpy(p, "0 ", 2);
                            p += 2;
                            continue;
                        }
                        // 下位 8 桁は変換済み。先頭の '0' だけを取り除く。
                        const auto w = packed[j];
                        const int skip = __builtin_ctzll(w ^ 0x3030303030303030ULL) / 8;
                        const auto part = w >> (8 * skip);
                        std::memcpy(p, &part, 8);
                        p += 8 - skip;
                        *p++ = ' ';
                    } else {
                        const unsigned h = y / 100000000;
                        *p = char('0' + h);
                        p += h != 0;
                        std::memcpy(p, packed + j, 8);
                        p[8] = ' ';
                        p += 9;
                    }
                }
            }
            pos = int(p - buf);
            for (; i < end; ++i) write(a[i].val(), ' ');
        }
        if (n) buf[pos - 1] = '\n';
    }
#endif

    template<class Mint>
    void write_many(const std::vector<Mint>& a, char sep = '\n') {
#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__)) && !defined(MODINT_PORTABLE)
        if (sep == ' ' && 100000000 <= Mint::mod() && Mint::mod() <= 1000000000 &&
            a.size() >= 256 && __builtin_cpu_supports("avx2")) {
            write_spaces(a);
            return;
        }
#endif
        const int n = int(a.size());
        for (int i = 0; i < n;) {
            const int end = i + std::min(1024, n - i);
            if (pos + 11 * (end - i) > int(sizeof(buf))) flush();
            if (Mint::mod() <= 10) {
                for (; i < end; ++i) {
                    buf[pos++] = char('0' + a[i].val());
                    buf[pos++] = sep;
                }
                continue;
            }
            if (sep == ' ') {
                for (; end - i >= 16; i += 16) {
                    unsigned any = 0;
                    for (int j = 0; j < 16; ++j) any |= a[i + j].val();
                    if (!any) {
                        std::memcpy(buf + pos, "0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 ", 32);
                        pos += 32;
                    } else {
                        for (int j = 0; j < 16; ++j) write(a[i + j].val(), sep);
                    }
                }
            }
            for (; i < end; ++i) {
                const unsigned x = a[i].val();
                if (x - 1 < 9999999) {
                    write(x, sep);
                    continue;
                }
                // 0 または 8〜10 桁。0 では最初の 1 文字だけを残す。
                const unsigned h = x / 100000000;
                buf[pos] = char('0' + h / 10);
                pos += h >= 10;
                buf[pos] = char('0' + h % 10);
                pos += h != 0;
                std::memcpy(buf + pos, digits + 4 * (x / 10000 % 10000), 4);
                std::memcpy(buf + pos + 4, digits + 4 * (x % 10000), 4);
                pos += x ? 8 : 1;
                buf[pos++] = sep;
            }
        }
        if (n) buf[pos - 1] = '\n';
    }
};

inline Input in;
inline Output out;

} // namespace io

#endif
