// verification-helper: PROBLEM https://judge.yosupo.jp/problem/bipartite_independent_set
#include "../../../Graph/MaxFlow.hpp"

#include <iostream>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    int l, r, m;
    std::cin >> l >> r >> m;
    const int s = l + r, t = s + 1;
    MaxFlow<int> graph(t + 1);
    graph.reserve(l + r + m);
    for (int u = 0; u < l; ++u) graph.add_edge(s, u, 1);
    for (int v = 0; v < r; ++v) graph.add_edge(l + v, t, 1);
    while (m--) {
        int u, v;
        std::cin >> u >> v;
        graph.add_edge(u, l + v, l + r + 1);
    }

    int k = l + r - graph.flow(s, t);
    const auto side = graph.min_cut(s);
    std::cout << k << '\n';
    for (int v = 0; v < l + r; ++v) {
        if (side[v] == (v < l)) std::cout << v << (--k ? ' ' : '\n');
    }
}
