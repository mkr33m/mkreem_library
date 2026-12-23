// verification-helper: PROBLEM https://judge.u-aizu.ac.jp/onlinejudge/description.jsp?id=DSL_2_G
#include <iostream>
#include "../../../DataStructure/LazySegtree_arith_add.hpp"

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n, q;
    std::cin >> n >> q;
    arith_add::LazySegtree_arith<long long> seg(n);
    while (q--) {
        int type, l, r;
        std::cin >> type >> l >> r;
        if (type == 0) {
            long long x;
            std::cin >> x;
            seg.apply(l - 1, r, {0, x});
        } else {
            std::cout << seg.prod(l - 1, r).sum << '\n';
        }
    }
}
