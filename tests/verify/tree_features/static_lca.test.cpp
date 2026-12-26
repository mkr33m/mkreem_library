// verification-helper: PROBLEM https://judge.yosupo.jp/problem/lca
#include "../../../Graph/LCA.hpp"
#include <iostream>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n, q;
    std::cin >> n >> q;
    Tree<> tree(n);
    for (int v = 1, p; v < n; ++v) {
        std::cin >> p;
        tree.add_directed_edge(p, v);
    }
    tree.build();
    const StaticLCA index(tree);
    while (q--) {
        int u, v;
        std::cin >> u >> v;
        std::cout << index.lca(u, v) << '\n';
    }
}
