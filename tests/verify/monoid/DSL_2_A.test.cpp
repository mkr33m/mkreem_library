// verification-helper: PROBLEM https://judge.u-aizu.ac.jp/onlinejudge/description.jsp?id=DSL_2_A
#include "../../../DataStructure/Segtree.hpp"
#include <iostream>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n, q;
    std::cin >> n >> q;
    MinSegtree<int> tree(n);
    while (q--) {
        int type, x, y;
        std::cin >> type >> x >> y;
        if (type == 0) tree.set(x, y);
        else std::cout << tree.prod(x, y + 1) << '\n';
    }
}
