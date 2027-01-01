// verification-helper: PROBLEM https://judge.yosupo.jp/problem/primitive_root
#include "../../../Math/primitive_root.hpp"
#include "../../../Others/FastIO.hpp"

int main() {
    FastIO io;
    int q;
    if (!io.read(q)) return 1;
    while (q--) {
        std::uint64_t p;
        if (!io.read(p)) return 1;
        io.write(primitive_root(p));
    }
}
