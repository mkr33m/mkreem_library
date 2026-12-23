#ifndef MKREEM_TEST_GEOMETRY_CHECKER_IO_HPP
#define MKREEM_TEST_GEOMETRY_CHECKER_IO_HPP

#include <charconv>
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
    ~CheckerIO() { flush(); }

    int read() {
        if (pos == end) refill();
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
        if (end - pos >= 8) {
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
        return negative ? -x : x;
    }

    void put(char c) {
        if (used == capacity) flush();
        output[used++] = c;
    }

    void write(int value, char delimiter) {
        if (capacity - used < 16) flush();
        used = int(std::to_chars(output + used, output + capacity - 1, value).ptr - output);
        output[used++] = delimiter;
    }
};

#endif
