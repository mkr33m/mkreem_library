// verification-helper: PROBLEM https://judge.yosupo.jp/problem/primitive_root
#include <charconv>
#include <cstdio>
#include "../../../Math/primitive_root.hpp"

int main() {
    // Q <= 100、各 p は最大 19 桁。入力と出力をそれぞれ 1 回にまとめる。
    char in[4096], out[4096];
    const char* cur = in;
    const char* end = in + std::fread(in, 1, sizeof(in), stdin);
    auto read = [&]() {
        while (cur != end && *cur <= ' ') ++cur;
        std::uint64_t x = 0;
        cur = std::from_chars(cur, end, x).ptr;
        return x;
    };
    const auto q = read();
    char* ptr = out;
    for (std::uint64_t i = 0; i < q; ++i) {
        ptr = std::to_chars(ptr, out + sizeof(out), primitive_root(read())).ptr;
        *ptr++ = '\n';
    }
    std::fwrite(out, 1, ptr - out, stdout);
}
