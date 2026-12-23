// verification-helper: PROBLEM https://judge.yosupo.jp/problem/two_edge_connected_components
#include "../../../Graph/Lowlink.hpp"

#include <iostream>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    int n, m;
    std::cin >> n >> m;
    Graph<> g(n);
    g.read(m, false, false, 0);
    Lowlink lowlink(g);
    std::cout << lowlink.component_count() << '\n';
    for (const auto& group : lowlink.two_edge_connected_components()) {
        std::cout << group.size();
        for (int v : group) std::cout << ' ' << v;
        std::cout << '\n';
    }
}
