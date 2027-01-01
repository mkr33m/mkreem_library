// verification-helper: PROBLEM https://judge.yosupo.jp/problem/primitive_root
#include <cstdio>
#include "../../../Math/primitive_root.hpp"

int main() {
    int q;
    if (std::scanf("%d", &q) != 1) return 0;
    while (q--) {
        unsigned long long p;
        if (std::scanf("%llu", &p) != 1) return 0;
        std::printf("%llu\n", static_cast<unsigned long long>(primitive_root(p)));
    }
}
