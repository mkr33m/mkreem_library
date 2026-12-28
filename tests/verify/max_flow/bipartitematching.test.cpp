// verification-helper: PROBLEM https://judge.yosupo.jp/problem/bipartitematching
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
    for (int i = 0; i < m; ++i) {
        int u, v;
        std::cin >> u >> v;
        graph.add_edge(u, l + v, 1);
    }
    for (int u = 0; u < l; ++u) graph.add_edge(s, u, 1);
    for (int v = 0; v < r; ++v) graph.add_edge(l + v, t, 1);

    std::cout << graph.flow(s, t) << '\n';
    for (int i = 0; i < m; ++i) {
        const auto e = graph.get_edge(i);
        if (e.flow) std::cout << e.from << ' ' << e.to - l << '\n';
    }
}
