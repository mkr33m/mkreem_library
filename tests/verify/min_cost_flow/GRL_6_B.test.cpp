// verification-helper: PROBLEM https://judge.u-aizu.ac.jp/onlinejudge/description.jsp?id=GRL_6_B
#include "../../../Graph/MinCostFlow.hpp"

#include <iostream>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    int n, m, f;
    std::cin >> n >> m >> f;
    MinCostFlow<int, long long> g(n);
    g.reserve(m);
    while (m--) {
        int u, v, c, d;
        std::cin >> u >> v >> c >> d;
        g.add_edge(u, v, c, d);
    }
    auto [sent, cost] = g.flow(0, n - 1, f);
    std::cout << (sent == f ? cost : -1) << '\n';
}
