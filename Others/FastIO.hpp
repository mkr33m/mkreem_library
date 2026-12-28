#ifndef FastIO_HPP
#define FastIO_HPP

#include <array>
#include <charconv>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <iterator>
#include <string>
#include <string_view>
#include <type_traits>
#include <vector>

#if defined(__x86_64__) && defined(__BYTE_ORDER__) && (defined(__GNUC__) || defined(__clang__))
#include <immintrin.h>
#endif

// 空白区切りの十進整数・文字列用。別の入出力処理とは混在させない。
class FastIO {
    static constexpr int capacity = 1 << 16;
    char input[capacity + 8], output[capacity];
    int pos = 0, end = 0, used = 0;
    std::FILE *in, *out;

    bool prepare() {
        while (true) {
            if (end - pos < 24) {
                end -= pos;
                std::memmove(input, input + pos, end);
                pos = 0;
                end += int(std::fread(input + end, 1, capacity - end, in));
                std::memset(input + end, 0, 8);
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
        // 先頭の最大 8 桁をまとめて、2 桁、4 桁、8 桁の順に合成。
        std::uint64_t v;
        std::memcpy(&v, input + pos, 8);
        const auto sep = (v - 0x3030303030303030ULL) & 0x8080808080808080ULL;
        const int len = sep ? __builtin_ctzll(sep) / 8 : 8;
        if (!len) return false;
        v = (v << (8 * (8 - len))) & 0x0f0f0f0f0f0f0f0fULL;
        v = (10 * v + (v >> 8)) & 0x00ff00ff00ff00ffULL;
        v = (100 * v + (v >> 16)) & 0x0000ffff0000ffffULL;
        x = U((v & 65535) * 10000 + (v >> 32));
        pos += len;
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
            // トークンが境界をまたぐ場合。prepare() は次の空白を飛ばすので使わない。
            pos = 0;
            end = int(std::fread(input, 1, capacity, in));
            std::memset(input + end, 0, 8);
            if (!end) return true;
        }
    }

#if defined(__x86_64__) && defined(__BYTE_ORDER__) && (defined(__GNUC__) || defined(__clang__))
    template<class T>
    __attribute__((target("avx2")))
    bool read_batch(std::vector<T>& a) {
        constexpr bool sign = std::is_signed_v<T>;
        T* p = a.data();
        std::size_t left = a.size();
        // n 桁を 16 バイトの右端に寄せる。上位ビットが立つ要素は shuffle で 0 になる。
        static constexpr signed char shifts[27] = {
            -16,-15,-14,-13,-12,-11,-10,-9,-8,-7,-6,-5,-4,-3,-2,-1,0,1,2,3,4,5,6,7,8,9,10
        };
        while (left >= 4) {
            if (end - pos >= 64) {
                const char* q = input + pos;
                const auto x = _mm256_loadu_si256((const __m256i*)q);
                const auto y = _mm256_loadu_si256((const __m256i*)(q + 32));
                const auto zero = _mm256_set1_epi8('0');
                // 符号付きでは +/- も数に含め、飽和減算で先頭の 0 に変換する。
                const auto sep = _mm256_set1_epi8(sign ? ' ' + 1 : '0');
                const unsigned lo = _mm256_movemask_epi8(_mm256_cmpgt_epi8(sep, x));
                const unsigned hi = _mm256_movemask_epi8(_mm256_cmpgt_epi8(sep, y));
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
                    auto s = _mm256_set_m128i(_mm_loadu_si128((const __m128i*)(shifts + (j - i - 1))),
                                              _mm_loadu_si128((const __m128i*)(shifts + i)));
                    auto t = _mm256_set_m128i(_mm_loadu_si128((const __m128i*)(shifts + (l - k - 1))),
                                              _mm_loadu_si128((const __m128i*)(shifts + (k - j - 1))));
                    u = _mm256_shuffle_epi8(_mm256_subs_epu8(u, zero), s);
                    v = _mm256_shuffle_epi8(_mm256_subs_epu8(v, zero), t);
                    // 2・4・8 桁ずつまとめ、上位 2 桁と下位 8 桁を合成する。
                    auto u2 = _mm256_maddubs_epi16(u, _mm256_set1_epi16(0x010a));
                    auto v2 = _mm256_maddubs_epi16(v, _mm256_set1_epi16(0x010a));
                    auto u4 = _mm256_madd_epi16(u2, _mm256_set1_epi32(0x10064));
                    auto v4 = _mm256_madd_epi16(v2, _mm256_set1_epi32(0x10064));
                    auto w = _mm256_madd_epi16(_mm256_packs_epi32(u4, v4), _mm256_set1_epi32(0x12710));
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
#if defined(__x86_64__) && defined(__BYTE_ORDER__) && (defined(__GNUC__) || defined(__clang__))
        if constexpr (std::is_same_v<T, unsigned> || std::is_same_v<T, int>)
            if (a.size() >= 32 && __builtin_cpu_supports("avx2")) return read_batch(a);
#endif
        return read_range(a);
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
    static char* decimal32(char* p, unsigned x) {
        static constexpr auto groups = [] {
            std::array<std::uint32_t, 10000> tab{};
            for (unsigned i = 0; i < 10000; ++i)
                tab[i] = 0x30303030u + i / 1000 + (i / 100 % 10 << 8)
                    + (i / 10 % 10 << 16) + (i % 10 << 24);
            return tab;
        }();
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
        const unsigned n = (digits[31 - __builtin_clz(x | 1)] + x) >> 32;
        if (x < 10000) {
            auto part = groups[x] >> ((4 - n) * 8);
            std::memcpy(p, &part, 4);
        } else {
            const auto low = groups[x % 10000], mid = groups[x / 10000 % 10000];
            const std::uint64_t upper = (std::uint64_t(mid) << 32) | groups[x / 100000000];
            auto front = upper >> ((12 - n) * 8);
            std::memcpy(p, &front, 8);
            std::memcpy(p + n - 4, &low, 4);
        }
        return p + n;
    }
#endif

public:
    explicit FastIO(std::FILE* in = stdin, std::FILE* out = stdout) : in(in), out(out) {}
    FastIO(const FastIO&) = delete;
    FastIO& operator=(const FastIO&) = delete;
    ~FastIO() { drain(); }

    template<class... Args>
    bool read(Args&... xs) { return (read_one(xs) && ...); }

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
        if constexpr (std::is_unsigned_v<T> && sizeof(T) <= 4) p = decimal32(output + used, x);
        else
#endif
            p = std::to_chars(output + used, output + capacity, x).ptr;
        *p++ = sep;
        used = int(p - output);
    }

    void write(std::string_view s, char sep = '\n') {
        while (!s.empty()) {
            if (used >= capacity) drain();
            const std::size_t room = capacity - used;
            const std::size_t len = room < s.size() ? room : s.size();
            std::memcpy(output + used, s.data(), len);
            used += int(len);
            s.remove_prefix(len);
        }
        put(sep);
    }

    template<class Range>
    void write_range(const Range& a, char sep = ' ', char last = '\n') {
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__ && defined(__GNUC__) && __SIZEOF_INT__ == 4
        if constexpr (std::is_same_v<Range, std::vector<unsigned>>) {
            if (a.empty()) return put(last);
            const unsigned* p = a.data();
            std::size_t n = a.size();
            while (n) {
                if (capacity - used < 11) drain();
                const std::size_t room = (capacity - used) / 11;
                const std::size_t k = n < room ? n : room;
                char* buffer = output + used;
                for (std::size_t j = 0; j < k; ++j) {
                    buffer = decimal32(buffer, p[j]);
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
