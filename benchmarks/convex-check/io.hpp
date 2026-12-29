#ifndef FastIO_HPP
#define FastIO_HPP

#include <array>
#include <charconv>
#include <climits>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <iterator>
#include <string>
#include <string_view>
#include <type_traits>
#include <vector>
#ifdef __linux__
#include <sys/mman.h>
#include <sys/stat.h>
#endif

#if defined(__x86_64__) && defined(__BYTE_ORDER__) && (defined(__GNUC__) || defined(__clang__))
#include <immintrin.h>
#endif

// 空白区切りの十進整数・文字列用。別の入出力処理とは混在させない。
class FastIO {
    static constexpr int capacity = 1 << 16;
    char buffer[capacity + 8], output[capacity];
    const char* input = buffer;
    char* mapped = nullptr;
#ifdef __linux__
    int mapped_size = 0;
#endif
    int pos = 0, end = 0, used = 0;
    std::FILE *in, *out;

    bool prepare() {
        while (true) {
            if (end - pos < 24) {
                end -= pos;
                // mmap の末尾も一度だけ余白付きバッファに移してから読む。
                std::memmove(buffer, input + pos, end);
                input = buffer;
                pos = 0;
                if (!mapped) end += int(std::fread(buffer + end, 1, capacity - end, in));
                std::memset(buffer + end, 0, 8);
            }
            if (pos == end) return false;
            if (static_cast<unsigned char>(input[pos]) > ' ') return true;
            ++pos;
        }
    }

    template<class T>
    bool read_one(T& value) {
        static_assert(std::is_integral_v<T> && sizeof(T) <= 8 && !std::is_same_v<T, bool>);
        using U = std::conditional_t<(sizeof(T) < 4), unsigned, std::make_unsigned_t<T>>;
        if ((end - pos < 24 || input[pos] <= ' ') && !prepare()) return false;
        bool negative = std::is_signed_v<T> && input[pos] == '-';
        pos += negative || input[pos] == '+';
        // 1 桁の操作番号はシフトや乗算なしで返す。
        if (input[pos + 1] <= ' ' && input[pos] >= '0') {
            const int d = input[pos++] - '0';
            value = T(negative ? -d : d);
            if (pos < end) ++pos;
            return true;
        }
        // 桁あふれのない入力では余分な桁は先頭の 0 に限られる。
        if (input[pos] == '0') {
            while (input[pos + 1] == '0') {
                ++pos;
                if (end - pos < 24 && !prepare()) return false;
            }
        }
        U x = 0;
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__ && defined(__GNUC__)
        // 右寄せした最大 8 桁を、2 桁、4 桁、8 桁の順に合成。
        auto parse_eight = [](std::uint64_t v) {
            v &= 0x0f0f0f0f0f0f0f0fULL;
            v = (10 * v + (v >> 8)) & 0x00ff00ff00ff00ffULL;
            v = (100 * v + (v >> 16)) & 0x0000ffff0000ffffULL;
            return std::uint32_t((v & 65535) * 10000 + (v >> 32));
        };
        std::uint64_t v;
        std::memcpy(&v, input + pos, 8);
        const auto sep = (v - 0x3030303030303030ULL) & 0x8080808080808080ULL;
        const int len = sep ? __builtin_ctzll(sep) / 8 : 8;
        if (!len) return false;
        x = U(parse_eight(v << (8 * (8 - len))));
        pos += len;
        if constexpr (sizeof(T) == 8) {
            // 16 桁以上なら次の 8 桁もまとめる。末尾の余白 8 バイトまで読める。
            if (len == 8) {
                std::memcpy(&v, input + pos, 8);
                if (!((v - 0x3030303030303030ULL) & 0x8080808080808080ULL)) {
                    x = x * 100000000 + parse_eight(v);
                    pos += 8;
                }
            }
        }
#else
        if (input[pos] < '0') return false;
#endif
        while (input[pos] >= '0') x = x * 10 + (input[pos++] - '0');
        if (pos < end) ++pos;
        if (negative) value = x ? T(-T(x - 1) - 1) : T{};
        else value = T(x);
        return true;
    }

    bool read_one(std::string& s) {
        if (!prepare()) return false;
        s.clear();
        for (;;) {
            int first = pos;
            while (pos < end && static_cast<unsigned char>(input[pos]) > ' ') ++pos;
            s.append(input + first, pos - first);
            if (pos < end) {
                ++pos;
                return true;
            }
            if (mapped) return true;
            // トークンが境界をまたぐ場合。prepare() は次の空白を飛ばすので使わない。
            pos = 0;
            end = int(std::fread(buffer, 1, capacity, in));
            std::memset(buffer + end, 0, 8);
            if (!end) return true;
        }
    }

#if defined(__x86_64__) && defined(__BYTE_ORDER__) && (defined(__GNUC__) || defined(__clang__))
    // n バイトを 16 バイトの右端に寄せる。負の添字は shuffle で 0 になる。
    __attribute__((target("avx2")))
    static __m128i right_align(int n) {
        static constexpr signed char shifts[27] = {
            -16,-15,-14,-13,-12,-11,-10,-9,-8,-7,-6,-5,-4,-3,-2,-1,0,1,2,3,4,5,6,7,8,9,10
        };
        return _mm_loadu_si128((const __m128i*)(shifts + n));
    }

    __attribute__((target("avx2")))
    static __m256i four_digit_groups(__m256i x) {
        // (10, 1)、(100, 1) をリトルエンディアンで詰めた値。
        const auto pairs = _mm256_maddubs_epi16(x, _mm256_set1_epi16(0x010a));
        return _mm256_madd_epi16(pairs, _mm256_set1_epi32(0x10064));
    }

    // 2 個とも変換できる場合だけ進める。途中で EOF の場合は通常の read_one に任せる。
    template<class T>
    __attribute__((target("avx2")))
    bool read_pair(T& a, T& b) {
        const char* q = input + pos;
        const auto x = _mm256_loadu_si256((const __m256i*)q);
        const auto sep = _mm256_cmpgt_epi8(_mm256_set1_epi8(' ' + 1), x);
        // 番兵を 2 個立てて ctz(0) を避ける。
        const unsigned mask = _mm256_movemask_epi8(sep) | (3u << 30);
        // どちらも符号なしの 1 桁なら桁の合成を省く。
        if ((mask & 15) == 10) {
            a = T(q[0] - '0');
            b = T(q[2] - '0');
            pos += 4;
            return true;
        }
        // 符号込みで各 1〜11 バイトなら、2 個目の先頭から 16 バイト読める。
        const int i = __builtin_ctz(mask), j = __builtin_ctz(mask & (mask - 1));
        if (unsigned(i - 1) >= 11 || unsigned(j - i - 2) >= 11) return false;
        const auto s = _mm256_set_m128i(right_align(j - i - 1), right_align(i));
        auto u = _mm256_inserti128_si256(x, _mm_loadu_si128((const __m128i*)(q + i + 1)), 1);
        u = _mm256_shuffle_epi8(_mm256_subs_epu8(u, _mm256_set1_epi8('0')), s);
        const auto u4 = four_digit_groups(u);
        auto w = _mm_packs_epi32(_mm256_castsi256_si128(u4), _mm256_extracti128_si256(u4, 1));
        w = _mm_madd_epi16(w, _mm_set1_epi32(0x12710));
        const auto hi = _mm_shuffle_epi32(w, _MM_SHUFFLE(2, 0, 2, 0));
        const auto lo = _mm_shuffle_epi32(w, _MM_SHUFFLE(3, 1, 3, 1));
        auto v = _mm_add_epi32(_mm_mullo_epi32(hi, _mm_set1_epi32(100000000)), lo);
        if constexpr (std::is_signed_v<T>) {
            const auto neg = _mm_setr_epi32(-(q[0] == '-'), -(q[i + 1] == '-'), 0, 0);
            v = _mm_sub_epi32(_mm_xor_si128(v, neg), neg);
        }
        a = T(_mm_cvtsi128_si32(v));
        b = T(_mm_extract_epi32(v, 1));
        pos += j + 1;
        return true;
    }

    template<class T>
    static constexpr bool wide_integer = std::is_integral_v<T> && sizeof(T) == 8 &&
                                         !std::is_const_v<T> && !std::is_volatile_v<T>;

    // pos >= 32 かつ end - pos >= 48 のときに呼ぶ。区切りの直前 32 バイトを
    // 取り出し、符号は飽和減算で、トークン外のバイトはマスクで 0 にする。
    template<class T, class U>
    __attribute__((target("avx2")))
    bool read_wide_pair(T& a, U& b) {
        const char* q = input + pos;
        // ASCII の数字・符号・空白では、33 を引くと空白の符号ビットだけが立つ。
        const auto limit = _mm256_set1_epi8(' ' + 1);
        const auto x = _mm256_loadu_si256((const __m256i*)q);
        const unsigned lo = _mm256_movemask_epi8(_mm256_sub_epi8(x, limit));
        if ((lo & 15) == 10) {
            a = T(q[0] - '0');
            b = U(q[2] - '0');
            pos += 4;
            return true;
        }
        const auto y = _mm256_loadu_si256((const __m256i*)(q + 16));
        const unsigned hi = _mm256_movemask_epi8(_mm256_sub_epi8(y, limit));
        // 2 個の番兵を立て、区切りが足りないときも ctz(0) を避ける。
        const std::uint64_t mask = lo | (std::uint64_t(hi) << 16) | (3ULL << 48);
        const int i = __builtin_ctzll(mask), j = __builtin_ctzll(mask & (mask - 1));
        const int n = j - i - 1;
        if (unsigned(i - 1) >= 20 || unsigned(n - 1) >= 20) return false;
        static constexpr auto keep = [] {
            std::array<unsigned char, 52> t{};
            for (int k = 32; k < 52; ++k) t[k] = 255;
            return t;
        }();
        auto u = _mm256_loadu_si256((const __m256i*)(q + i - 32));
        auto v = _mm256_loadu_si256((const __m256i*)(q + j - 32));
        const auto zero = _mm256_set1_epi8('0');
        u = _mm256_and_si256(_mm256_subs_epu8(u, zero), _mm256_loadu_si256((const __m256i*)(keep.data() + i)));
        v = _mm256_and_si256(_mm256_subs_epu8(v, zero), _mm256_loadu_si256((const __m256i*)(keep.data() + n)));
        // 8 桁ごとの並びは [0, 上位 a, 0, 上位 b, 中位 a, 下位 a, 中位 b, 下位 b]。
        const auto w = decimal_groups(u, v);
        const auto high = _mm256_castsi256_si128(w), low = _mm256_extracti128_si256(w, 1);
        const auto tail = _mm_add_epi64(_mm_mul_epu32(low, _mm_set1_epi32(100000000)), _mm_srli_epi64(low, 32));
        constexpr std::uint64_t base = 10000000000000000ULL;
        // AVX2 の 32×32→64 bit 乗算で、上位 4 桁に 10^16 を掛ける。
        const auto prefix = _mm_srli_epi64(high, 32);
        auto z = _mm_add_epi64(tail, _mm_mul_epu32(prefix, _mm_set1_epi32(int(base))));
        z = _mm_add_epi64(z, _mm_mullo_epi32(high, _mm_set1_epi32(int(base >> 32))));
        if constexpr (std::is_signed_v<T> || std::is_signed_v<U>) {
            const auto neg = _mm_set_epi64x(-(q[i + 1] == '-'), -(q[0] == '-'));
            z = _mm_sub_epi64(_mm_xor_si128(z, neg), neg);
        }
        a = T(_mm_cvtsi128_si64(z));
        b = U(_mm_extract_epi64(z, 1));
        pos += j + 1;
        return true;
    }

    template<class T>
    __attribute__((target("avx2")))
    bool read_wide_batch(T* a, std::size_t n) {
        std::size_t i = 0;
        while (i < n) {
            if (i + 1 < n && pos >= 32 && end - pos >= 48 && read_wide_pair(a[i], a[i + 1])) {
                i += 2;
            } else if (!read_one(a[i++])) {
                return false;
            }
        }
        return true;
    }

    // 16 バイトごとに右寄せした整数を、上位と下位の各 8 桁に分ける。
    __attribute__((target("avx2")))
    static __m256i decimal_groups(__m256i a, __m256i b) {
        const auto a4 = four_digit_groups(a), b4 = four_digit_groups(b);
        return _mm256_madd_epi16(_mm256_packs_epi32(a4, b4), _mm256_set1_epi32(0x12710));
    }

    __attribute__((target("avx2")))
    static __m256i select_groups(__m256i a, __m256i b, const signed char* indices) {
        auto s = _mm256_load_si256((const __m256i*)indices);
        auto t = _mm256_load_si256((const __m256i*)(indices + 32));
        return decimal_groups(_mm256_shuffle_epi8(a, s), _mm256_shuffle_epi8(b, t));
    }

    __attribute__((target("avx2")))
    static void store_four(unsigned* p, __m256i w) {
        auto z = _mm256_add_epi32(_mm256_mullo_epi32(w, _mm256_set1_epi32(100000000)),
                                  _mm256_srli_epi64(w, 32));
        auto order = _mm256_setr_epi32(0, 2, 4, 6, 0, 0, 0, 0);
        _mm_storeu_si128((__m128i*)p, _mm256_castsi256_si128(_mm256_permutevar8x32_epi32(z, order)));
    }

    __attribute__((target("avx2")))
    static void store_eight(unsigned* p, __m256i w, __m256i v) {
        auto a = _mm256_castsi256_ps(w), b = _mm256_castsi256_ps(v);
        auto hi = _mm256_castps_si256(_mm256_shuffle_ps(a, b, _MM_SHUFFLE(2, 0, 2, 0)));
        auto lo = _mm256_castps_si256(_mm256_shuffle_ps(a, b, _MM_SHUFFLE(3, 1, 3, 1)));
        auto z = _mm256_add_epi32(_mm256_mullo_epi32(hi, _mm256_set1_epi32(100000000)), lo);
        _mm256_storeu_si256((__m256i*)p, _mm256_permute4x64_epi64(z, _MM_SHUFFLE(3, 1, 2, 0)));
    }

    __attribute__((target("avx2"), always_inline))
    static unsigned read_dense(const char* q, __m256i x, unsigned* p, bool eight, int& pos) {
        // 7～9 桁が続く場合、区切り位置から 4 個分の並べ替えを一度に求める。
        // 先頭組は [0, 32), [8, 40)、後続組は [37, 69), [48, 80) を並行して読む。
        // 先頭 4 個が区切りを含めて 38～40 バイトなら、最後の区切りが [37, 40) に入る。
        // 各組の偶数番目と奇数番目を別レジスタに置き、16 バイトごとに 1 個を取り出す。
        struct Tables {
            std::uint64_t head[256]{}, tail[1024]{};
            alignas(32) signed char select[243][64]{};
        };
        // 有効な位置パターン間で衝突しないように選んだ乗算ハッシュの係数。
        constexpr auto head_mul = 0x2602d41051c3b881ULL, tail_mul = 0x5b6d8a522e1cffb6ULL;
        static constexpr auto table = [] {
            Tables tab{};
            for (auto& h : tab.head) h = ~0ULL;
            for (auto& h : tab.tail) h = ~0ULL;
            int index = 0;
            for (int start = 0; start <= 3; ++start) {
                // pattern の 3 進数の各桁が、4 個の整数の桁数から 7 を引いた値。
                for (int pattern = 0; pattern < 81; ++pattern) {
                    // 後続組は直前の区切りも検査し、2 個目の開始位置が 48 以上の場合に限る。
                    if (start && start + 8 + pattern % 3 < 11) continue;
                    std::uint64_t mask = start ? 1ULL << (start - 1) : 0;
                    int offset = start;
                    for (int i = 0, x = pattern; i < 4; ++i, x /= 3) {
                        const int n = 7 + x % 3;
                        const int base = (i / 2) * 16 + (i % 2) * (start ? 11 : 8);
                        auto* row = tab.select[index] + (i % 2) * 32 + (i / 2) * 16;
                        for (int j = 0; j < 16; ++j)
                            row[j] = j < 16 - n ? -1 : offset - base + j - 16 + n;
                        offset += n;
                        mask |= 1ULL << offset++;
                    }
                    // 81 通りと 162 通りを別々にハッシュし、検索時は全ビットを照合する。
                    // 上位は区切り位置、下位 8 ビットは 243 行のうちの行番号。
                    const auto entry = (mask << 8) | index++;
                    if (!start) tab.head[(mask * head_mul) >> 56] = entry;
                    else tab.tail[(mask * tail_mul) >> 54] = entry;
                }
            }
            return tab;
        }();
        const auto zero = _mm256_set1_epi8('0');
        const auto a0 = _mm256_sub_epi8(x, zero);
        const auto a1 = _mm256_sub_epi8(_mm256_loadu_si256((const __m256i*)(q + 8)), zero);
        const unsigned lo = _mm256_movemask_epi8(a0), hi = _mm256_movemask_epi8(a1);
        if (eight && (lo & 65535) == 0xaaaa) {
            // 1 桁と区切り文字の繰り返しは偶数バイトを取り出すだけでよい。
            auto digits = _mm_and_si128(_mm256_castsi256_si128(a0), _mm_set1_epi16(255));
            _mm256_storeu_si256((__m256i*)p, _mm256_cvtepu16_epi32(digits));
            pos += 16;
            return 8;
        }
        const auto head = lo | (std::uint64_t(hi) << 8);
        const auto entry = table.head[(head * head_mul) >> 56];
        if ((entry >> 8) != head) return 0;
        auto w = select_groups(a0, a1, table.select[entry & 255]);
        if (eight) {
            const auto b0 = _mm256_sub_epi8(_mm256_loadu_si256((const __m256i*)(q + 37)), zero);
            const auto b1 = _mm256_sub_epi8(_mm256_loadu_si256((const __m256i*)(q + 48)), zero);
            const unsigned low = _mm256_movemask_epi8(b0), high = _mm256_movemask_epi8(b1);
            const auto tail = low | (std::uint64_t(high) << 11);
            const auto next = table.tail[(tail * tail_mul) >> 54];
            if ((next >> 8) == tail) {
                store_eight(p, w, select_groups(b0, b1, table.select[next & 255]));
                // 最後の区切りの次まで進める。4 個だけのときも同様。
                pos += 80 - __builtin_clz(high | 1);
                return 8;
            }
        }
        store_four(p, w);
        pos += 40 - __builtin_clz(hi | 1);
        return 4;
    }

    // 8 個の 32 bit 積の上半分。
    __attribute__((target("avx2")))
    static __m256i high_product(__m256i x, int c) {
        auto k = _mm256_set1_epi32(c);
        auto a = _mm256_mul_epu32(x, k);
        auto b = _mm256_mul_epu32(_mm256_srli_epi64(x, 32), k);
        return _mm256_blend_epi32(_mm256_shuffle_epi32(a, 0xb1), b, 0xaa);
    }

    // 2 桁ずつの整数から 8 桁の文字列へ。先頭の 0 の列にだけ桁上がりを伝える。
    __attribute__((target("avx2")))
    static __m256i padded_digits(__m256i x) {
        auto t = _mm256_mulhi_epu16(x, _mm256_set1_epi16(6554));
        auto d = _mm256_sub_epi16(_mm256_slli_epi16(x, 8), _mm256_mullo_epi16(t, _mm256_set1_epi16(2559)));
        auto z = _mm256_cmpeq_epi8(d, _mm256_setzero_si256());
        auto lead = _mm256_xor_si256(z, _mm256_add_epi64(z, _mm256_set1_epi64x(1)));
        return _mm256_sub_epi8(_mm256_or_si256(d, _mm256_set1_epi8('0')),
                                _mm256_and_si256(lead, _mm256_set1_epi8(16)));
    }

    __attribute__((target("avx2"), always_inline))
    static inline void pack_eight(char* dst, __m256i a) {
        // q = a / 10, h = a / 10^5。上の 8 桁を 4 桁ずつ、次に 2 桁ずつ分ける。
        auto q = high_product(a, 429496730);
        auto h = _mm256_srli_epi32(high_product(a, 1407374884), 15);
        auto t = _mm256_sub_epi32(_mm256_add_epi32(a, _mm256_set1_epi32(0x2030)),
                                 _mm256_mullo_epi32(q, _mm256_set1_epi32(10)));
        auto v = _mm256_add_epi32(_mm256_slli_epi32(q, 16),
                                 _mm256_mullo_epi32(h, _mm256_set1_epi32(1 - 65536 * 10000)));
        auto x = _mm256_srli_epi16(_mm256_mulhi_epu16(v, _mm256_set1_epi16(5243)), 3);
        auto y = _mm256_sub_epi16(v, _mm256_mullo_epi16(x, _mm256_set1_epi16(100)));
        auto u = padded_digits(_mm256_unpacklo_epi16(x, y));
        auto w = padded_digits(_mm256_unpackhi_epi16(x, y));
        // 各 128 bit レーンで 4 個分の上位 8 桁と、末尾の 1 桁・空白を合成。
        auto m = _mm256_alignr_epi8(w, u, 14);
        auto l = _mm256_or_si256(
            _mm256_shuffle_epi8(u, _mm256_broadcastsi128_si256(
                _mm_setr_epi8(0,1,2,3,4,5,6,7,-1,-1,8,9,10,11,12,13))),
            _mm256_shuffle_epi8(t, _mm256_broadcastsi128_si256(
                _mm_setr_epi8(-1,-1,-1,-1,-1,-1,-1,-1,0,1,-1,-1,-1,-1,-1,-1))));
        auto r = _mm256_or_si256(
            _mm256_shuffle_epi8(m, _mm256_broadcastsi128_si256(
                _mm_setr_epi8(0,1,-1,-1,2,3,4,5,6,7,8,9,-1,-1,10,11))),
            _mm256_shuffle_epi8(t, _mm256_broadcastsi128_si256(
                _mm_setr_epi8(-1,-1,4,5,-1,-1,-1,-1,-1,-1,-1,-1,8,9,-1,-1))));
        auto e = _mm256_alignr_epi8(_mm256_shuffle_epi32(t, 0xff), w, 10);
        _mm_storeu_si128((__m128i*)dst, _mm256_castsi256_si128(l));
        _mm_storeu_si128((__m128i*)(dst + 16), _mm256_castsi256_si128(r));
        _mm_storel_epi64((__m128i*)(dst + 32), _mm256_castsi256_si128(e));
        _mm_storeu_si128((__m128i*)(dst + 40), _mm256_extracti128_si256(l, 1));
        _mm_storeu_si128((__m128i*)(dst + 56), _mm256_extracti128_si256(r, 1));
        _mm_storel_epi64((__m128i*)(dst + 72), _mm256_extracti128_si256(e, 1));
    }

    // 9 桁以内の連続した区間を 16 個ずつ変換。出力先の空きの確認はブロック単位。
    __attribute__((target("avx2")))
    std::size_t write_nine(const std::uint32_t* p, std::size_t n) {
        std::size_t i = 0;
        const auto limit = _mm256_set1_epi32(1000000000);
        while (n - i >= 16) {
            if (capacity - used < 160) drain();
            const std::size_t room = (capacity - used) / 160;
            const std::size_t k = (n - i) / 16;
            const std::size_t stop = i + 16 * (k < room ? k : room);
            char* dst = output + used;
            for (; i < stop; i += 16, dst += 160) {
                auto a = _mm256_loadu_si256((const __m256i*)(p + i));
                auto b = _mm256_loadu_si256((const __m256i*)(p + i + 8));
                auto mx = _mm256_max_epu32(a, b);
                if (_mm256_movemask_epi8(_mm256_cmpeq_epi32(mx, _mm256_max_epu32(mx, limit)))) {
                    used = int(dst - output);
                    return i;
                }
                pack_eight(dst, a);
                pack_eight(dst + 80, b);
            }
            used = int(dst - output);
        }
        if (n - i >= 8) {
            auto a = _mm256_loadu_si256((const __m256i*)(p + i));
            if (!_mm256_movemask_epi8(_mm256_cmpeq_epi32(a, _mm256_max_epu32(a, limit)))) {
                if (capacity - used < 80) drain();
                pack_eight(output + used, a);
                used += 80;
                i += 8;
            }
        }
        return i;
    }

    __attribute__((target("avx2")))
    void read_eight(unsigned*& p, std::size_t& left) {
        using V = __m256i;
        const auto zero = _mm256_set1_epi8('0');
        const auto lo = _mm256_setr_epi8(
            0,1,2,3,4,5,6,7,-1,-1,-1,-1,-1,-1,-1,-1, 2,3,4,5,6,7,8,9,-1,-1,-1,-1,-1,-1,-1,-1);
        const auto hi = _mm256_setr_epi8(
            -1,-1,-1,-1,-1,-1,-1,-1,5,6,7,8,9,10,11,12, -1,-1,-1,-1,-1,-1,-1,-1,7,8,9,10,11,12,13,14);
        while (left >= 8 && end - pos >= 72) {
            const char* q = input + pos;
            V a = _mm256_sub_epi8(_mm256_loadu_si256((const V*)q), zero);
            V b = _mm256_sub_epi8(_mm256_loadu_si256((const V*)(q + 4)), zero);
            V c = _mm256_sub_epi8(_mm256_loadu_si256((const V*)(q + 36)), zero);
            V d = _mm256_sub_epi8(_mm256_loadu_si256((const V*)(q + 40)), zero);

            unsigned bad = (unsigned(_mm256_movemask_epi8(a)) ^ 0x04020100u)
                         | (unsigned(_mm256_movemask_epi8(b)) ^ 0x80402010u)
                         | (unsigned(_mm256_movemask_epi8(c)) ^ 0x04020100u)
                         | (unsigned(_mm256_movemask_epi8(d)) ^ 0x80402010u);
            if (bad) break;

            V x = _mm256_or_si256(_mm256_shuffle_epi8(a, lo), _mm256_shuffle_epi8(b, hi));
            V y = _mm256_or_si256(_mm256_shuffle_epi8(c, lo), _mm256_shuffle_epi8(d, hi));
            V z = decimal_groups(x, y);
            _mm256_storeu_si256((V*)p, _mm256_permute4x64_epi64(z, 0xd8));
            p += 8;
            left -= 8;
            pos += 72;
        }
    }

    // 9 桁と区切り 1 バイトの組が連続する間は、8 個ごとの並べ替えを固定する。
    __attribute__((target("avx2")))
    void read_nine(unsigned*& p, std::size_t& left) {
        using V = __m256i;
        const auto zero = _mm256_set1_epi8('0');
        const auto lo = _mm256_setr_epi8(
            1,2,3,4,5,6,7,8,-1,-1,-1,-1,-1,-1,-1,-1, 5,6,7,8,9,10,11,12,-1,-1,-1,-1,-1,-1,-1,-1);
        const auto hi = _mm256_setr_epi8(
            -1,-1,-1,-1,-1,-1,-1,-1,3,4,5,6,7,8,9,10, -1,-1,-1,-1,-1,-1,-1,-1,7,8,9,10,11,12,13,14);
        const auto head = _mm256_setr_epi8(
            0,-1,-1,-1,10,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1, 4,-1,-1,-1,14,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1);
        while (left >= 8 && end - pos >= 80) {
            const char* q = input + pos;
            V a = _mm256_sub_epi8(_mm256_loadu_si256((const V*)q), zero);
            V b = _mm256_sub_epi8(_mm256_loadu_si256((const V*)(q + 8)), zero);
            V c = _mm256_sub_epi8(_mm256_loadu_si256((const V*)(q + 40)), zero);
            V d = _mm256_sub_epi8(_mm256_loadu_si256((const V*)(q + 48)), zero);
            // 4 個ごとの区切りは 9, 19, 29, 39 番目。一致しない組は消費しない。
            unsigned bad = (unsigned(_mm256_movemask_epi8(a)) ^ 0x20080200u)
                         | (unsigned(_mm256_movemask_epi8(b)) ^ 0x80200802u)
                         | (unsigned(_mm256_movemask_epi8(c)) ^ 0x20080200u)
                         | (unsigned(_mm256_movemask_epi8(d)) ^ 0x80200802u);
            if (bad) break;
            V h = _mm256_unpacklo_epi64(_mm256_shuffle_epi8(a, head), _mm256_shuffle_epi8(c, head));
            V x = _mm256_or_si256(_mm256_shuffle_epi8(a, lo), _mm256_shuffle_epi8(b, hi));
            V y = _mm256_or_si256(_mm256_shuffle_epi8(c, lo), _mm256_shuffle_epi8(d, hi));
            V low = decimal_groups(x, y);
            V z = _mm256_add_epi32(low, _mm256_mullo_epi32(h, _mm256_set1_epi32(100000000)));
            _mm256_storeu_si256((V*)p, _mm256_permute4x64_epi64(z, 0xd8));
            p += 8;
            left -= 8;
            pos += 80;
        }
    }

    template<class T>
    __attribute__((target("avx2")))
    bool read_batch(T* p, std::size_t left) {
        constexpr bool sign = std::is_signed_v<T>;
        if constexpr (!sign) {
            if (left >= 64) { read_nine(p, left); read_eight(p, left); }
        }
        while (left >= 4) {
            if (end - pos >= 64) {
                const char* q = input + pos;
                const auto x = _mm256_loadu_si256((const __m256i*)q);
                if constexpr (!sign) {
                    const unsigned n = read_dense(q, x, p, left >= 8 && end - pos >= 80, pos);
                    if (n) {
                        p += n;
                        left -= n;
                        continue;
                    }
                }
                const auto y = _mm256_loadu_si256((const __m256i*)(q + 32));
                const auto zero = _mm256_set1_epi8('0');
                // 符号付きでは +/- も数に含め、飽和減算で先頭の 0 に変換する。
                const auto sep = _mm256_set1_epi8(' ' + 1);
                const unsigned lo = _mm256_movemask_epi8(sign ? _mm256_cmpgt_epi8(sep, x) : _mm256_sub_epi8(x, zero));
                const unsigned hi = _mm256_movemask_epi8(sign ? _mm256_cmpgt_epi8(sep, y) : _mm256_sub_epi8(y, zero));
                // 最大 48 バイト。末尾に番兵を立て、区切りが不足しても ctz(0) を避ける。
                std::uint64_t mask = lo | (std::uint64_t(hi) << 32) | (15ULL << 60);
                const int i = __builtin_ctzll(mask);
                mask &= mask - 1;
                const int j = __builtin_ctzll(mask);
                mask &= mask - 1;
                const int k = __builtin_ctzll(mask);
                const int l = __builtin_ctzll(mask & (mask - 1));
                constexpr unsigned length = sign ? 11 : 10;
                if (unsigned(i - 1) < length && unsigned(j - i - 2) < length &&
                    unsigned(k - j - 2) < length && unsigned(l - k - 2) < length) {
                    auto u = _mm256_inserti128_si256(x, _mm_loadu_si128((const __m128i*)(q + i + 1)), 1);
                    auto v = _mm256_set_m128i(_mm_loadu_si128((const __m128i*)(q + k + 1)),
                                              _mm_loadu_si128((const __m128i*)(q + j + 1)));
                    auto s = _mm256_set_m128i(right_align(j - i - 1), right_align(i));
                    auto t = _mm256_set_m128i(right_align(l - k - 1), right_align(k - j - 1));
                    u = _mm256_shuffle_epi8(_mm256_subs_epu8(u, zero), s);
                    v = _mm256_shuffle_epi8(_mm256_subs_epu8(v, zero), t);
                    auto w = decimal_groups(u, v);
                    auto z = _mm256_add_epi32(_mm256_mullo_epi32(w, _mm256_set1_epi32(100000000)),
                                              _mm256_srli_epi64(w, 32));
                    const auto order = _mm256_setr_epi32(0, 4, 2, 6, 0, 0, 0, 0);
                    auto values = _mm256_castsi256_si128(_mm256_permutevar8x32_epi32(z, order));
                    if constexpr (sign) {
                        const auto signs = _mm_setr_epi32(q[0], q[i + 1], q[j + 1], q[k + 1]);
                        const auto neg = _mm_cmpeq_epi32(signs, _mm_set1_epi32('-'));
                        values = _mm_sub_epi32(_mm_xor_si128(values, neg), neg);
                    }
                    _mm_storeu_si128((__m128i*)p, values);
                    pos += l + 1;
                    p += 4;
                    left -= 4;
                    continue;
                }
            }
            // 連続する空白、+ 符号、先頭の 0 が多い数、バッファ境界。
            if (!read_one(*p++)) return false;
            --left;
        }
        while (left--) if (!read_one(*p++)) return false;
        return true;
    }
#endif

    template<class T>
    bool read_one(std::vector<T>& a) {
        return read_n(a.data(), a.size());
    }
    template<class T, std::size_t N>
    bool read_one(std::array<T, N>& a) { return read_range(a); }
    template<class T, std::size_t N>
    bool read_one(T (&a)[N]) { return read_range(a); }

    template<class Range>
    bool read_range(Range& a) {
        for (auto& x : a) if (!read_one(x)) return false;
        return true;
    }

    void drain() {
        if (used) {
            std::fwrite(output, 1, used, out);
            used = 0;
        }
    }

    // write(char) は従来通り十進表記。新しい行出力でのみ char を文字扱いする。
    template<class T>
    void item(const T& x, char sep) {
        if constexpr (std::is_same_v<T, char>) {
            put(x);
            put(sep);
        } else {
            write(x, sep);
        }
    }

#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__ && defined(__GNUC__) && __SIZEOF_INT__ == 4
    static std::uint32_t four_digits(unsigned x) {
        static constexpr auto groups = [] {
            std::array<std::uint32_t, 10000> tab{};
            for (unsigned i = 0; i < 10000; ++i)
                tab[i] = 0x30303030u + i / 1000 + (i / 100 % 10 << 8)
                    + (i / 10 % 10 << 16) + (i % 10 << 24);
            return tab;
        }();
        return groups[x];
    }

    static unsigned digit_count(unsigned x) {
        // 最上位ビットごとに十進の桁数は高々 2 通り。10 の冪を境に桁上がりさせる。
        static constexpr auto digits = [] {
            std::array<std::uint64_t, 32> tab{};
            std::uint64_t base = 10, len = 1;
            for (int i = 0; i < 32; ++i) {
                if ((1ULL << i) >= base) {
                    base *= 10;
                    ++len;
                }
                tab[i] = ((len + 1) << 32) - (base < (1ULL << 32) ? base : (1ULL << 32));
            }
            return tab;
        }();
        return (digits[31 - __builtin_clz(x | 1)] + x) >> 32;
    }

    static char* decimal32(char* p, unsigned x) {
        const unsigned n = digit_count(x);
        if (x < 10000) {
            auto part = four_digits(x) >> ((4 - n) * 8);
            std::memcpy(p, &part, 4);
        } else {
            const auto low = four_digits(x % 10000), mid = four_digits(x / 10000 % 10000);
            const std::uint64_t upper = (std::uint64_t(mid) << 32) | four_digits(x / 100000000);
            auto front = upper >> ((12 - n) * 8);
            std::memcpy(p, &front, 8);
            std::memcpy(p + n - 4, &low, 4);
        }
        return p + n;
    }

    static char* decimal64(char* p, std::uint64_t x) {
        if (x < 100000000) return decimal32(p, unsigned(x));
        // 上位 1～4 桁は必要な文字数と一緒に引く。
        struct Prefix { unsigned word, len; };
        static constexpr auto prefix = [] {
            std::array<Prefix, 1845> table{};
            for (unsigned i = 1; i < table.size(); ++i) {
                unsigned v = 0, n = 0;
                for (unsigned j = i; j; j /= 10) {
                    v = (v << 8) | ('0' + j % 10);
                    ++n;
                }
                table[i] = {v, n};
            }
            return table;
        }();
        // q[i] - 10000 * q[i+1] は 0..9999。各商を x から独立に求め、
        // 下位 32 bit のみで差を取っても、元の 4 桁を取り出せる。
        const unsigned q3 = unsigned(x / 1000000000000ULL);
        const unsigned q2 = unsigned(x / 100000000);
        const unsigned q1 = unsigned(x / 10000);
        const auto b = four_digits(q2 - q3 * 10000u);
        const auto c = four_digits(q1 - q2 * 10000u);
        const auto d = four_digits(unsigned(x) - q1 * 10000u);
        if (x < 10000000000000000ULL) {
            // 9～16 桁。上位 8 桁を詰めて書き、余った部分を下位 8 桁で上書きする。
            const unsigned n = digit_count(q2);
            const auto upper = std::uint64_t(b) << 32 | four_digits(q3);
            const auto front = upper >> ((8 - n) * 8);
            std::memcpy(p, &front, 8);
            p += n;
        } else {
            const unsigned q4 = unsigned(x / 10000000000000000ULL);
            const auto first = prefix[q4];
            const auto a = four_digits(q3 - q4 * 10000u);
            std::memcpy(p, &first.word, 4);
            p += first.len;
            std::memcpy(p, &a, 4);
            std::memcpy(p + 4, &b, 4);
            p += 8;
        }
        std::memcpy(p, &c, 4);
        std::memcpy(p + 4, &d, 4);
        return p + 8;
    }

    template<class T>
    static char* decimal(char* p, T x) {
        using U = std::conditional_t<(sizeof(T) <= 4), unsigned, std::uint64_t>;
        U magnitude = U(x);
        if constexpr (std::is_signed_v<T>) {
            // 非負なら次の数字で上書きする。最小値の絶対値も符号なしで求める。
            *p = '-';
            p += x < 0;
            if (x < 0) magnitude = U(0) - magnitude;
        }
        if constexpr (sizeof(T) <= 4) return decimal32(p, magnitude);
        else return decimal64(p, magnitude);
    }

    template<class Range> struct IntegerVector : std::false_type {};
    template<class T, class Alloc>
    struct IntegerVector<std::vector<T, Alloc>>
        : std::bool_constant<std::is_integral_v<T> && (sizeof(T) == 4 || sizeof(T) == 8)> {};
#endif

public:
    explicit FastIO(std::FILE* in = stdin, std::FILE* out = stdout) : in(in), out(out) {}
    FastIO(const FastIO&) = delete;
    FastIO& operator=(const FastIO&) = delete;
    ~FastIO() {
        drain();
#ifdef __linux__
        if (mapped) ::munmap(mapped, mapped_size);
#endif
    }

    // 読み始める前に呼ぶ。入力ファイルは破棄まで変更せず、他の読み取りとは混在させない。
    bool try_map_input() {
#ifdef __linux__
        if (mapped || end || pos) return false;
        struct stat st{};
        const int fd = ::fileno(in);
        if (fd < 0 || ::fstat(fd, &st) || !S_ISREG(st.st_mode) ||
            st.st_size <= 0 || st.st_size > INT_MAX || ::ftello(in) != 0) return false;
        void* p = ::mmap(nullptr, st.st_size, PROT_READ, MAP_PRIVATE, fd, 0);
        if (p == MAP_FAILED) return false;
        input = mapped = static_cast<char*>(p);
        end = mapped_size = int(st.st_size);
        return true;
#else
        return false;
#endif
    }

    template<class T>
    bool read_n(T* p, std::size_t n) {
#if defined(__x86_64__) && defined(__BYTE_ORDER__) && (defined(__GNUC__) || defined(__clang__))
        if constexpr (std::is_same_v<T, unsigned> || std::is_same_v<T, int>)
            if (n >= 32 && __builtin_cpu_supports("avx2")) return read_batch(p, n);
        if constexpr (wide_integer<T>)
            if (n >= 32 && __builtin_cpu_supports("avx2")) return read_wide_batch(p, n);
#endif
        for (std::size_t i = 0; i < n; ++i) if (!read_one(p[i])) return false;
        return true;
    }

    template<class... Args>
    bool read(Args&... xs) {
#if defined(__x86_64__) && defined(__BYTE_ORDER__) && (defined(__GNUC__) || defined(__clang__))
        if constexpr (sizeof...(Args) == 2 &&
                      ((std::is_same_v<Args, int> && ...) || (std::is_same_v<Args, unsigned> && ...))) {
            if (end - pos >= 32 && __builtin_cpu_supports("avx2") && read_pair(xs...)) return true;
        }
        if constexpr (sizeof...(Args) == 2 && (wide_integer<Args> && ...)) {
            if (pos >= 32 && end - pos >= 48 && __builtin_cpu_supports("avx2") && read_wide_pair(xs...))
                return true;
        }
#endif
        return (read_one(xs) && ...);
    }

    // 空白や NUL も区別せず、先読み済みの部分から順に取り出す。
    std::size_t read_bytes(char* dst, std::size_t n) {
        if (!n) return 0;
        const std::size_t left = end - pos;
        const std::size_t k = left < n ? left : n;
        if (k) {
            std::memcpy(dst, input + pos, k);
            pos += int(k);
        }
        return k == n || mapped ? k : k + std::fread(dst + k, 1, n - k, in);
    }

    // read(char&) は従来通り整数。こちらは空白を飛ばして 1 バイト読む。
    bool read_char(char& c) {
        if (!prepare()) return false;
        c = input[pos++];
        return true;
    }

    void flush() {
        drain();
        std::fflush(out);
    }
    void put(char c) {
        if (used >= capacity) drain();
        output[used++] = c;
    }
    template<class T, std::enable_if_t<std::is_integral_v<T>, int> = 0>
    void write(T x, char sep = '\n') {
        static_assert(std::is_integral_v<T> && sizeof(T) <= 8 && !std::is_same_v<T, bool>);
        if (capacity - used < 22) drain();
        char* p;
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__ && defined(__GNUC__) && __SIZEOF_INT__ == 4
        p = decimal(output + used, x);
#else
        p = std::to_chars(output + used, output + capacity, x).ptr;
#endif
        *p++ = sep;
        used = int(p - output);
    }

    // 区切りなし。大きな文字列は出力バッファを経由せずに書く。
    void write_bytes(std::string_view s) {
        if (s.empty()) return;
        if (s.size() >= capacity) {
            drain();
            std::fwrite(s.data(), 1, s.size(), out);
            return;
        }
        if (s.size() > std::size_t(capacity - used)) drain();
        std::memcpy(output + used, s.data(), s.size());
        used += int(s.size());
    }

    void write(std::string_view s, char sep = '\n') {
        write_bytes(s);
        put(sep);
    }

    // 各整数を最小幅 width に空白で右寄せし、空白区切りで 1 行出力する。
    void write_padded(const std::uint32_t* p, std::size_t n, unsigned width) {
        if (!n) return put('\n');
#if defined(__x86_64__) && defined(__BYTE_ORDER__) && (defined(__GNUC__) || defined(__clang__))
        if (width == 9 && n >= 8 && __builtin_cpu_supports("avx2")) {
            const auto k = write_nine(p, n);
            if (k == n) {
                output[used - 1] = '\n';
                return;
            }
            p += k;
            n -= k;
        }
#endif
        for (std::size_t i = 0; i < n; ++i) {
            char digits[10];
            const unsigned len = unsigned(std::to_chars(digits, digits + 10, p[i]).ptr - digits);
            for (unsigned j = len; j < width; ++j) put(' ');
            write(std::string_view(digits, len), i + 1 == n ? '\n' : ' ');
        }
    }

    template<class Range>
    void write_range(const Range& a, char sep = ' ', char last = '\n') {
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__ && defined(__GNUC__) && __SIZEOF_INT__ == 4
        if constexpr (IntegerVector<Range>::value) {
            if (a.empty()) return put(last);
            using T = typename Range::value_type;
            constexpr int width = sizeof(T) == 8 ? 21 : (std::is_signed_v<T> ? 12 : 11);
            const T* p = a.data();
            std::size_t n = a.size();
            while (n) {
                if (capacity - used < width) drain();
                const std::size_t room = (capacity - used) / width;
                const std::size_t k = n < room ? n : room;
                char* buffer = output + used;
                for (std::size_t j = 0; j < k; ++j) {
                    buffer = decimal(buffer, p[j]);
                    *buffer++ = sep;
                }
                p += k;
                n -= k;
                used = int(buffer - output);
            }
            output[used - 1] = last;
            return;
        }
#endif
        using std::begin;
        using std::end;
        auto i = begin(a), stop = end(a);
        if (i == stop) {
            put(last);
            return;
        }
        for (;;) {
            auto current = i++;
            item(*current, i == stop ? last : sep);
            if (i == stop) break;
        }
    }

    template<class... Args>
    void writeln(const Args&... xs) {
        if constexpr (sizeof...(xs) == 0) {
            put('\n');
        } else {
            std::size_t n = sizeof...(xs);
            (item(xs, --n ? ' ' : '\n'), ...);
        }
    }
};

#endif // FastIO_HPP
