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

    template<class Mint>
    void write_many(const std::vector<Mint>& a, char sep = '\n') {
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
                for (; i + 16 <= end; i += 16) {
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
