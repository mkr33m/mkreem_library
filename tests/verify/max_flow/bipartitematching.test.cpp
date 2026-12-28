// verification-helper: PROBLEM https://judge.yosupo.jp/problem/bipartitematching
#include "../../../Graph/MaxFlow.hpp"

#include <charconv>
#include <cstdio>

// この問題の入力は非負整数のみ。
static int read_int() {
    auto next = []() -> int {
        static unsigned char buf[1 << 16];
        static std::size_t pos = 0, len = 0;
        if (pos == len) {
            pos = 0;
            len = std::fread(buf, 1, sizeof buf, stdin);
            if (!len) return EOF;
        }
        return buf[pos++];
    };
    int c = next(), x = 0;
    while (c != EOF && c <= ' ') c = next();
    while ('0' <= c && c <= '9') {
        x = 10 * x + (c - '0');
        c = next();
    }
    return x;
}

int main() {
    const int l = read_int(), r = read_int(), m = read_int();
    const int s = l + r, t = s + 1;
    MaxFlow<int> graph(t + 1);
    graph.reserve(l + r + m);
    for (int i = 0; i < m; ++i) {
        const int u = read_int(), v = read_int();
        graph.add_edge(u, l + v, 1);
    }
    for (int u = 0; u < l; ++u) graph.add_edge(s, u, 1);
    for (int v = 0; v < r; ++v) graph.add_edge(l + v, t, 1);

    static char buf[1 << 16];
    char* ptr = buf;
    auto write_int = [&](int x, char sep) {
        if (buf + sizeof buf - ptr < 12) {
            std::fwrite(buf, 1, ptr - buf, stdout);
            ptr = buf;
        }
        ptr = std::to_chars(ptr, buf + sizeof buf, x).ptr;
        *ptr++ = sep;
    };
    write_int(graph.flow(s, t), '\n');
    for (int i = 0; i < m; ++i) {
        const auto e = graph.get_edge(i);
        if (!e.flow) continue;
        write_int(e.from, ' ');
        write_int(e.to - l, '\n');
    }
    std::fwrite(buf, 1, ptr - buf, stdout);
}
