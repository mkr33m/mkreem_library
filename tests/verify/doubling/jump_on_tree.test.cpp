// verification-helper: PROBLEM https://judge.yosupo.jp/problem/jump_on_tree
#include <iostream>
#include "../../../Graph/TreeDoubling.hpp"

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n, q;
    std::cin >> n >> q;
    Tree<> tree(n);
    for (int i = 1; i < n; ++i) {
        int u, v; std::cin >> u >> v;
        tree.add_edge(u, v);
    }
    tree.build();
    TreeDoubling<> db(tree);
    while (q--) {
        int s, t, k;
        std::cin >> s >> t >> k;
        std::cout << db.jump(s, t, k) << '\n';
    }
}
