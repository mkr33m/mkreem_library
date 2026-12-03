// verification-helper: PROBLEM https://judge.yosupo.jp/problem/tree_diameter
#include "../../../Graph/Tree.hpp"

#include <iostream>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    int n;
    std::cin >> n;
    Tree<long long> tree(n);
    for (int i = 1; i < n; ++i) {
        int u, v;
        long long weight;
        std::cin >> u >> v >> weight;
        tree.add_edge(u, v, weight);
    }
    auto path = tree.get_tree_diameter();
    std::cout << tree.get_diameter_length() << ' ' << path.size() << '\n';
    for (std::size_t i = 0; i < path.size(); ++i) {
        std::cout << path[i] << (i + 1 == path.size() ? '\n' : ' ');
    }
}
