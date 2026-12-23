#ifndef MKREEM_TEST_GEOMETRY_CHECKER_IO_HPP
#define MKREEM_TEST_GEOMETRY_CHECKER_IO_HPP

#include <array>
#include <cstdio>
#include <cstring>
#include <cstdint>

// Library Checker point sets use whitespace-separated integers in [-10^9, 10^9].
class CheckerIO {
    static constexpr int capacity = 1 << 16;
    char input[capacity + 1], output[capacity];
    int pos = 0, end = 0, used = 0;

    void refill() {
        std::memmove(input, input + pos, end - pos);
        end -= pos;
        pos = 0;
        end += int(std::fread(input + end, 1, capacity - end, stdin));
        input[end] = 0;
    }

    void flush() {
        std::fwrite(output, 1, used, stdout);
        used = 0;
    }

public:
    CheckerIO() { refill(); }
    ~CheckerIO() { flush(); }

    template <bool long_numbers = true>
    int read() {
        while (input[pos] <= ' ') {
            if (pos == end) {
                refill();
                if (!end) return 0;
            } else {
                ++pos;
            }
        }
        if (end - pos < 12) refill();
        bool negative = input[pos] == '-';
        pos += negative;
        int x = 0;
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
        // Decode eight ASCII digits together, reducing pairs, then groups of four.
        if (long_numbers && end - pos >= 8) {
            std::uint64_t v;
            std::memcpy(&v, input + pos, 8);
            if (!(((v + 0x4646464646464646ULL) | (v - 0x3030303030303030ULL)) & 0x8080808080808080ULL)) {
                v &= 0x0f0f0f0f0f0f0f0fULL;
                v = (v * 10 + (v >> 8)) & 0x00ff00ff00ff00ffULL;
                v = (v * 100 + (v >> 16)) & 0x0000ffff0000ffffULL;
                x = int((v & 0xffff) * 10000 + (v >> 32));
                pos += 8;
            }
        }
#endif
        while (input[pos] >= '0' && input[pos] <= '9') {
            x = 10 * x + input[pos++] - '0';
        }
        if (pos < end) ++pos;  // Consume one delimiter.
        return negative ? -x : x;
    }

    void put(char c) {
        if (used == capacity) flush();
        output[used++] = c;
    }

    void write(int value, char delimiter) {
        if (capacity - used < 16) flush();
        // Write groups of four decimal digits, with leading zeros after the first.
        static constexpr auto digits = [] {
            std::array<char, 40000> table{};
            for (int i = 0; i < 10000; ++i) {
                int x = i;
                for (int j = 3; j >= 0; --j) {
                    table[4 * i + j] = char('0' + x % 10);
                    x /= 10;
                }
            }
            return table;
        }();
        if (value < 0) {
            output[used++] = '-';
            value = -value;
        }
        auto four = [&](int x) {
            std::memcpy(output + used, digits.data() + 4 * x, 4);
            used += 4;
        };
        if (value >= 100000000) {
            int first = value / 100000000;
            if (first == 10) output[used++] = '1';
            output[used++] = char('0' + first % 10);
            four(value / 10000 % 10000);
            four(value % 10000);
        } else {
            int first = value < 10000 ? value : value / 10000;
            int pad = (first < 1000) + (first < 100) + (first < 10);
            std::memcpy(output + used, digits.data() + 4 * first + pad, 4 - pad);
            used += 4 - pad;
            if (value >= 10000) four(value % 10000);
        }
        output[used++] = delimiter;
    }
};

#endif
