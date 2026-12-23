// verification-helper: PROBLEM https://judge.yosupo.jp/problem/shortest_path
#include "../../../Graph/Graph.hpp"

#include <iostream>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    int n, m, s, t;
    std::cin >> n >> m >> s >> t;
    Graph<long long> g(n);
    g.read(m, true, true, 0);
    auto [dist, prev] = g.Dijkstra(s);
    if (dist[t] == std::numeric_limits<long long>::max()) {
        std::cout << -1 << '\n';
        return 0;
    }
    auto path = g.path(s, t, prev);
    std::cout << dist[t] << ' ' << path.size() << '\n';
    for (const auto& e : path) std::cout << e.from << ' ' << e.to << '\n';
}
