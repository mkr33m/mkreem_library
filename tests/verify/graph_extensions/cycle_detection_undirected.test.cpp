// verification-helper: PROBLEM https://judge.yosupo.jp/problem/cycle_detection_undirected
#include "../../../Graph/Graph.hpp"

#include <iostream>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    int n, m;
    std::cin >> n >> m;
    Graph<> g(n);
    g.read(m, false, false, 0);
    auto cycle = g.find_cycle(false);
    if (cycle.empty()) {
        std::cout << -1 << '\n';
        return 0;
    }
    std::cout << cycle.size() << '\n';
    for (std::size_t i = 0; i < cycle.size(); ++i)
        std::cout << cycle[i].from << (i + 1 == cycle.size() ? '\n' : ' ');
    for (std::size_t i = 0; i < cycle.size(); ++i)
        std::cout << cycle[i].id << (i + 1 == cycle.size() ? '\n' : ' ');
}
