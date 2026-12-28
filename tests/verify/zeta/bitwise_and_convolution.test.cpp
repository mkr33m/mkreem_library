// verification-helper: PROBLEM https://judge.yosupo.jp/problem/bitwise_and_convolution
#include "../../../Math/bitwise_convolution.hpp"
#include "../../../Math/ModInt.hpp"
#include <charconv>
#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__))
#include <immintrin.h>
#endif
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <utility>
#include <vector>

namespace {
using Mint = ModInt998244353;
char buf[1 << 16];
std::size_t pos, end_pos;

bool refill() {
    pos = 0;
    end_pos = std::fread(buf, 1, sizeof(buf), stdin);
    return end_pos != 0;
}

unsigned read_uint() {
    for (;;) {
        if (pos == end_pos && !refill()) return 0;
        if (buf[pos] > ' ') break;
        ++pos;
    }
    unsigned x = 0;
    do {
        x = 10 * x + (buf[pos++] - '0');
        if (pos == end_pos && !refill()) break;
    } while (buf[pos] > ' ');
    if (pos < end_pos) ++pos;
    return x;
}

#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__))
// 空白位置を一度に調べ、8・9 桁の値を 4 個ずつ読む。短い数や連続空白は通常経路へ。
__attribute__((target("avx2")))
void read_bulk(Mint* a, Mint* end) {
    while (end - a >= 4) {
        if (end_pos - pos >= 48) {
            const char* p = buf + pos;
            const auto lo = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(p));
            const auto hi = _mm_loadu_si128(reinterpret_cast<const __m128i*>(p + 32));
            const unsigned m = _mm256_movemask_epi8(_mm256_cmpgt_epi8(_mm256_set1_epi8('0'), lo));
            const unsigned h = _mm_movemask_epi8(_mm_cmpgt_epi8(_mm_set1_epi8('0'), hi));
            // 入力値は 9 桁以下。先頭 48 バイトに少なくとも 4 個の区切りがある。
            std::uint64_t mask = m | (std::uint64_t(h) << 32) | (15ULL << 48);
            int stop[4];
            for (int j = 0; j < 4; ++j) {
                stop[j] = __builtin_ctzll(mask);
                mask &= mask - 1;
            }
            const int i = stop[0] + 1, j = stop[1] + 1, k = stop[2] + 1, l = stop[3] + 1;
            if (unsigned(i - 9) <= 1 && unsigned(j - i - 9) <= 1 &&
                unsigned(k - j - 9) <= 1 && unsigned(l - k - 9) <= 1) {
                const auto first = _mm_unpacklo_epi64(_mm256_castsi256_si128(lo),
                    _mm_loadl_epi64(reinterpret_cast<const __m128i*>(p + i)));
                const auto second = _mm_unpacklo_epi64(_mm_loadl_epi64(reinterpret_cast<const __m128i*>(p + j)),
                    _mm_loadl_epi64(reinterpret_cast<const __m128i*>(p + k)));
                auto v = _mm256_set_m128i(second, first);
                v = _mm256_sub_epi8(v, _mm256_set1_epi8('0'));
                v = _mm256_maddubs_epi16(v, _mm256_set1_epi16(0x010a));
                v = _mm256_madd_epi16(v, _mm256_set1_epi32(0x00010064));
                unsigned d[8];
                _mm256_storeu_si256(reinterpret_cast<__m256i*>(d), v);
                const int start[] = {0, i, j, k};
                for (int t = 0; t < 4; ++t) {
                    const unsigned x = d[2 * t] * 10000 + d[2 * t + 1];
                    const unsigned y = p[start[t] + 8] - '0';
                    a[t] = Mint::raw(y < 10 ? x * 10 + y : x);
                }
                pos += l;
                a += 4;
                continue;
            }
        }
        for (int t = 0; t < 4; ++t) *a++ = Mint::raw(read_uint());
    }
    while (a != end) *a++ = Mint::raw(read_uint());
}
#endif

void read_array(std::vector<Mint>& a) {
#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__))
    if (__builtin_cpu_supports("avx2")) return read_bulk(a.data(), a.data() + a.size());
#endif
    for (auto& x : a) x = Mint::raw(read_uint());
}

void print(const std::vector<Mint>& c) {
    static char digits[10000][4];
    for (int i = 0; i < 10000; ++i)
        for (int j = 3, x = i; j >= 0; --j, x /= 10) digits[i][j] = '0' + x % 10;
    char* p = buf;
    for (Mint v : c) {
        if (p > buf + sizeof(buf) - 10) {
            std::fwrite(buf, 1, p - buf, stdout);
            p = buf;
        }
        const unsigned x = v.val();
        if (x < 10000000) {
            p = std::to_chars(p, p + 9, x).ptr;
        } else {
            *p = '0' + x / 100000000;
            p += x >= 100000000;
            std::memcpy(p, digits[x / 10000 % 10000], 4);
            std::memcpy(p + 4, digits[x % 10000], 4);
            p += 8;
        }
        *p++ = ' ';
    }
    p[-1] = '\n';
    std::fwrite(buf, 1, p - buf, stdout);
}
} // namespace

int main() {
    const int size = 1 << read_uint();
    std::vector<Mint> a(size), b(size);
    read_array(a);
    read_array(b);
    print(and_convolution(std::move(a), std::move(b)));
}
