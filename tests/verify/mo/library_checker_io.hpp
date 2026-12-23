#ifndef MKREEM_MO_LIBRARY_CHECKER_IO_HPP
#define MKREEM_MO_LIBRARY_CHECKER_IO_HPP

#include <charconv>
#include <cstdio>
#include <vector>

namespace mo_verify {
// 入力はすべて非負整数。
inline int read_int() {
    static char buffer[1 << 16];
    static std::size_t pos = 0, end = 0;
    int x = 0;
    bool started = false;
    for (;;) {
        if (pos == end) {
            pos = 0;
            end = std::fread(buffer, 1, sizeof(buffer), stdin);
            if (!end) return x;
        }
        char c = buffer[pos++];
        if (c < '0') {
            if (started) return x;
        } else {
            x = x * 10 + (c - '0');
            started = true;
        }
    }
}

template<class T>
void write_answers(const std::vector<T>& ans) {
    char buffer[1 << 16];
    char* p = buffer;
    for (T x : ans) {
        if (buffer + sizeof(buffer) - p < 32) {
            std::fwrite(buffer, 1, p - buffer, stdout);
            p = buffer;
        }
        p = std::to_chars(p, buffer + sizeof(buffer), x).ptr;
        *p++ = '\n';
    }
    std::fwrite(buffer, 1, p - buffer, stdout);
}
} // namespace mo_verify

#endif // MKREEM_MO_LIBRARY_CHECKER_IO_HPP
