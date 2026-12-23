// verification-helper: PROBLEM https://judge.yosupo.jp/problem/cycle_detection
#include "../../../Graph/Graph.hpp"

#include <iostream>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    int n, m;
    std::cin >> n >> m;
    Graph<> g(n);
    g.read(m, false, true, 0);
    auto cycle = g.find_cycle(true);
    if (cycle.empty()) {
        std::cout << -1 << '\n';
        return 0;
    }
    std::cout << cycle.size() << '\n';
    for (const auto& e : cycle) std::cout << e.id << '\n';
}
