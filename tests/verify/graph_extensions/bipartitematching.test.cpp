// verification-helper: PROBLEM https://judge.yosupo.jp/problem/bipartitematching
#include "../../../Graph/BipartiteMatching.hpp"

#include <iostream>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    int l, r, m;
    std::cin >> l >> r >> m;
    BipartiteMatching matching(l, r);
    while (m--) {
        int u, v;
        std::cin >> u >> v;
        matching.add_edge(u, v);
    }
    std::cout << matching.max_matching() << '\n';
    for (auto [u, v] : matching.pairs()) std::cout << u << ' ' << v << '\n';
}
