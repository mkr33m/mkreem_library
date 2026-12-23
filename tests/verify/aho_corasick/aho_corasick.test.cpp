// verification-helper: PROBLEM https://judge.yosupo.jp/problem/aho_corasick
#include "../../../String/AhoCorasick.hpp"
#include <charconv>
#include <cstdio>
#include <cstring>
#include <string_view>
#include <vector>

namespace {
// 読み込んだ文字列は build_links が完了するまで保持する。
constexpr int capacity = 1 << 16;
// 全パターンの長さの和・個数はいずれも 10^6 以下。
char input[2000032], output[capacity];
struct Digits { char head[4], tail[3]; int length; };
Digits digits[1000];
int wi = 0;

void flush() {
    std::fwrite(output, 1, wi, stdout);
    wi = 0;
}
void write_int(int x, char end) {
    if (wi + 12 > capacity) flush();
    // 通常の表記と、下 3 桁を 0 埋めした表記を使い分ける。
    if (x >= 1000000) {
        wi = int(std::to_chars(output + wi, output + capacity, x).ptr - output);
    } else {
        const auto& d = digits[x >= 1000 ? x / 1000 : x];
        std::memcpy(output + wi, d.head, 4);
        wi += d.length;
        if (x >= 1000) {
            std::memcpy(output + wi, digits[x % 1000].tail, 3);
            wi += 3;
        }
    }
    output[wi++] = end;
}
}

int main() {
    for (int i = 0; i < 1000; ++i) {
        auto& d = digits[i];
        d.length = int(std::to_chars(d.head, d.head + 4, i).ptr - d.head);
        int x = i;
        for (int j = 2; j >= 0; --j, x /= 10) d.tail[j] = char('0' + x % 10);
    }
    if (!std::fread(input, 1, sizeof(input) - 1, stdin)) return 0;
    const char* p = input;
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
