// verification-helper: PROBLEM https://judge.yosupo.jp/problem/bipartitematching
#include "../../../Graph/MaxFlow.hpp"

#include <charconv>
#include <cstdio>
#include <cstring>
#include <cstdint>
#include <utility>
#include <vector>

int main() {
    // 最大 20 万辺。CRLF でも各辺 13 バイト以下。出力にも同じ領域を使う。
    static char buf[1 << 22];
    const auto len = std::fread(buf, 1, sizeof buf - 4, stdin);
    if (!len || len == sizeof buf - 4) return 1;
    buf[len] = 0;
    const char* p = buf;
    auto read_int = [&]() {
        while (*p <= ' ') {
            if (!*p) return 0;
            ++p;
        }
        int x = 0;
        // 数字と空白のみ。4 バイトの上位 4 ビットがすべて 3 なら一括変換する。
        std::uint32_t word;
        std::memcpy(&word, p, sizeof word);
        if ((word & 0xf0f0f0f0u) == 0x30303030u) {
            x = p[0] * 1000 + p[1] * 100 + p[2] * 10 + p[3] - '0' * 1111;
            p += 4;
        }
        while (*p >= '0') x = 10 * x + (*p++ - '0');
        ++p;
        return x;
    };
    const int l = read_int(), r = read_int(), m = read_int();
    if (l > 100000 || r > 100000 || m > 200000) return 1;
    std::vector<std::pair<int, int>> edges;
    edges.reserve(m);
    for (int i = 0; i < m; ++i) {
        const int u = read_int(), v = read_int();
        edges.emplace_back(u, v);
    }

    const auto mate = MaxFlow<int>::bipartite_matching(l, r, edges);
    // 組数は最大 6 桁。先頭の 7 バイトを空け、組を列挙してから書き込む。
    int count = 0;
    char* ptr = buf + 7;

    // 頂点番号は最大 5 桁。下 4 桁はまとめて書く。
    char digits[10000][4];
    for (int i = 0; i < 10000; ++i) {
        int x = i;
        for (int j = 3; j >= 0; --j, x /= 10) digits[i][j] = '0' + x % 10;
    }
    auto write_vertex = [&](int x, char sep) {
        if (x >= 1000) {
            *ptr = '0' + x / 10000;
            ptr += x >= 10000;
            std::memcpy(ptr, digits[x % 10000], 4);
            ptr += 4;
        } else {
            ptr = std::to_chars(ptr, ptr + 3, x).ptr;
        }
        *ptr++ = sep;
    };
    for (int u = 0; u < l; ++u) {
        if (mate[u] < 0) continue;
        ++count;
        write_vertex(u, ' ');
        write_vertex(mate[u], '\n');
    }
    char* first = buf + 7;
    *--first = '\n';
    do {
        *--first = '0' + count % 10;
        count /= 10;
    } while (count);
    std::fwrite(first, 1, ptr - first, stdout);
}
