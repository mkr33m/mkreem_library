// verification-helper: PROBLEM https://judge.yosupo.jp/problem/two_sat
#include "../../../Graph/TwoSAT.hpp"

#include <charconv>
#include <cstdio>
#include <cstdlib>

namespace {
int get_char() {
    static char buffer[1 << 16];
    static std::size_t pos = 0, len = 0;
    if (pos == len) {
        pos = 0;
        len = std::fread(buffer, 1, sizeof(buffer), stdin);
        if (len == 0) return EOF;
    }
    return buffer[pos++];
}

int read_int() {
    int c = get_char();
    while (c != EOF && c != '-' && (c < '0' || c > '9')) c = get_char();
    const bool negative = c == '-';
    if (negative) c = get_char();
    int x = 0;
    while ('0' <= c && c <= '9') {
        x = 10 * x + (c - '0');
        c = get_char();
    }
    return negative ? -x : x;
}
}

int main() {
    int n = read_int(), m = read_int();
    TwoSAT ts(n);
    ts.reserve(m);
    while (m--) {
        int a = read_int(), b = read_int();
        read_int();
        ts.add_clause(std::abs(a) - 1, a > 0, std::abs(b) - 1, b > 0);
    }
    if (!ts.satisfiable()) {
        std::puts("s UNSATISFIABLE");
        return 0;
    }
    std::puts("s SATISFIABLE");
    std::vector<char> out(12 * n + 4);
    char* p = out.data();
    *p++ = 'v';
    for (int i = 0; i < n; ++i) {
        *p++ = ' ';
        p = std::to_chars(p, out.data() + out.size(), ts.value(i) ? i + 1 : -i - 1).ptr;
    }
    *p++ = ' ';
    *p++ = '0';
    *p++ = '\n';
    std::fwrite(out.data(), 1, p - out.data(), stdout);
}
