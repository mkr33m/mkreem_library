// verification-helper: PROBLEM https://judge.yosupo.jp/problem/min_cost_b_flow
#include "../../../Graph/MinCostBFlow.hpp"

#include <iostream>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    int n, m;
    std::cin >> n >> m;
    MinCostBFlow<> g(n);
    g.reserve(m);
    for (int v = 0; v < n; ++v) {
        long long b;
        std::cin >> b;
        g.add_supply(v, b);
    }
    for (int i = 0; i < m; ++i) {
        int s, t;
        long long l, u, c;
        std::cin >> s >> t >> l >> u >> c;
        g.add_edge(s, t, l, u, c);
    }
    if (!g.solve()) {
        std::cout << "infeasible\n";
        return 0;
    }
    auto z = g.cost();
    if (z < 0) std::cout << '-', z = -z;
    char digits[40];
    int len = 0;
    do {
        digits[len++] = char('0' + z % 10);
        z /= 10;
    } while (z);
    while (len) std::cout << digits[--len];
    std::cout << '\n';
    for (int v = 0; v < n; ++v) std::cout << g.potential(v) << '\n';
    for (int i = 0; i < m; ++i) std::cout << g.get_edge(i).flow << '\n';
}
