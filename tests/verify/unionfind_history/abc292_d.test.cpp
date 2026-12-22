// verification-helper: PROBLEM https://atcoder.jp/contests/abc292/tasks/abc292_d
#include "../../../DataStructure/GraphUnionFind.hpp"
#include <iostream>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n, m;
    std::cin >> n >> m;
    GraphUnionFind uf(n);
    while (m--) {
        int u, v;
        std::cin >> u >> v;
        uf.add_edge(u - 1, v - 1);
    }
    for (int r : uf.roots()) {
        if (!uf.is_unicyclic(r)) {
            std::cout << "No\n";
            return 0;
        }
    }
    std::cout << "Yes\n";
}
