// verification-helper: PROBLEM https://judge.yosupo.jp/problem/aho_corasick
#include "../../../String/AhoCorasick.hpp"
#include <charconv>
#include <cstdio>
#include <string_view>
#include <vector>

namespace {
// 読み込んだ文字列は build_links が完了するまで保持する。
constexpr int capacity = 1 << 16;
char input[capacity], output[capacity];
int wi = 0;

void flush() {
    std::fwrite(output, 1, wi, stdout);
    wi = 0;
}
void write_int(int x, char end) {
    if (wi + 12 > capacity) flush();
    wi = int(std::to_chars(output + wi, output + capacity, x).ptr - output);
    output[wi++] = end;
}
}

int main() {
    std::string data;
    data.reserve(2000032);
    while (auto n = std::fread(input, 1, capacity, stdin)) data.append(input, n);
    const char* p = data.data();
    int n = 0;
    while (*p >= '0' && *p <= '9') n = 10 * n + (*p++ - '0');
    std::vector<std::string_view> patterns;
    patterns.reserve(n);
    for (int i = 0; i < n; ++i) {
        while (*p <= ' ') ++p;
        const char* begin = p;
        while (*p > ' ') ++p;
        patterns.emplace_back(begin, p - begin);
    }
    auto links = AhoCorasick<26, 'a'>::build_links(patterns);
    int states = int(links.parent.size());
    write_int(states, '\n');
    for (int v = 1; v < states; ++v) {
        write_int(links.parent[v], ' ');
        write_int(links.fail[v], '\n');
    }
    for (int i = 0; i < n; ++i) write_int(links.terminal[i], i + 1 == n ? '\n' : ' ');
    flush();
}
