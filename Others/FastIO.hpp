#ifndef FastIO_HPP
#define FastIO_HPP

#include <charconv>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <type_traits>

// 空白区切りの十進整数用。別の入出力処理とは混在させない。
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
            if (input[pos] > ' ') return true;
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

    void drain() {
        if (used) {
            std::fwrite(output, 1, used, out);
            used = 0;
        }
    }

public:
    explicit FastIO(std::FILE* in = stdin, std::FILE* out = stdout) : in(in), out(out) {}
    FastIO(const FastIO&) = delete;
    FastIO& operator=(const FastIO&) = delete;
    ~FastIO() { drain(); }

    template<class... Args>
    bool read(Args&... xs) { return (read_one(xs) && ...); }

    void flush() {
        drain();
        std::fflush(out);
    }
    void put(char c) {
        if (used == capacity) drain();
        output[used++] = c;
    }
    template<class T>
    void write(T x, char sep = '\n') {
        static_assert(std::is_integral_v<T> && sizeof(T) <= 8 && !std::is_same_v<T, bool>);
        if (capacity - used < 22) drain();
        auto p = std::to_chars(output + used, output + capacity, x).ptr;
        *p++ = sep;
        used = int(p - output);
    }
};

#endif // FastIO_HPP
