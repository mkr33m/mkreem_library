#ifndef MODINT_YOSUPO_IO_HPP
#define MODINT_YOSUPO_IO_HPP

#include <cstdio>
#include <cstring>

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

    void zeros16() {
        if (pos + 32 > int(sizeof(buf))) flush();
        std::memcpy(buf + pos, "0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 ", 32);
        pos += 32;
    }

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
};

inline Input in;
inline Output out;

} // namespace io

#endif
