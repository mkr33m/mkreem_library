// verification-helper: PROBLEM https://judge.u-aizu.ac.jp/onlinejudge/description.jsp?id=DSL_2_I
#include <iostream>
#include "../../../DataStructure/LazySegtree_arith.hpp"

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n, q;
    std::cin >> n >> q;
    arith::LazySegtree_arith<long long> seg(n);
    while (q--) {
        int type, l, r;
        std::cin >> type >> l >> r;
        if (type == 0) {
            long long x;
            std::cin >> x;
            seg.apply(l, r + 1, {0, x});
        } else {
            std::cout << seg.prod(l, r + 1).sum << '\n';
        }
    }
}
