// verification-helper: PROBLEM https://judge.yosupo.jp/problem/jump_on_tree
#include "../../../Graph/EulerTour.hpp"
#include <iostream>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n, q;
    std::cin >> n >> q;
    Tree<> tree(n);
    for (int i = 1; i < n; ++i) {
        int u, v;
        std::cin >> u >> v;
        tree.add_edge(u, v);
    }
    EulerTour tour(tree);
    while (q--) {
        int u, v, k;
        std::cin >> u >> v >> k;
        std::cout << tour.jump(u, v, k) << '\n';
    }
}
