// verification-helper: PROBLEM https://judge.yosupo.jp/problem/two_sat
#include "../../../Graph/TwoSAT.hpp"

#include <charconv>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace {
// 1 行がバッファの境界をまたぐ場合だけ未処理部分を移動する。
char buf[1 << 16];
char* p = buf;
char* last = buf;

void refill() {
    const auto rest = last - p;
    std::memmove(buf, p, rest);
    p = buf;
    last = buf + rest + std::fread(buf + rest, 1, sizeof(buf) - 1 - rest, stdin);
    *last = 0;
}

int read_int() {
    while (*p == ' ' || *p == '\n' || *p == '\r') ++p;
    const bool neg = *p == '-';
    p += neg;
    int x = *p++ - '0';
    while (*p >= '0' && *p <= '9') x = x * 10 + (*p++ - '0');
    return neg ? -x : x;
}
}

int main() {
    refill();
    p += 5; // "p cnf"
    int n = read_int(), m = read_int();
    TwoSAT ts(n);
    ts.reserve(m);
    while (m--) {
        if (last - p < 32) refill();
        int a = read_int(), b = read_int();
        read_int(); // 行末の 0
        ts.add_clause(std::abs(a) - 1, a > 0, std::abs(b) - 1, b > 0);
    }
    if (!ts.satisfiable()) {
        std::puts("s UNSATISFIABLE");
        return 0;
    }
    std::puts("s SATISFIABLE");
    // 入力をすべて読み終えたので、出力にも同じバッファを使う。
    char* dest = buf;
    *dest++ = 'v';
    for (int i = 0; i < n; ++i) {
        if (buf + sizeof(buf) - dest < 16) {
            std::fwrite(buf, 1, dest - buf, stdout);
            dest = buf;
        }
        *dest++ = ' ';
        dest = std::to_chars(dest, buf + sizeof(buf), ts.value(i) ? i + 1 : -i - 1).ptr;
    }
    *dest++ = ' ';
    *dest++ = '0';
    *dest++ = '\n';
    std::fwrite(buf, 1, dest - buf, stdout);
}
