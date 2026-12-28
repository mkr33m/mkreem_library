// verification-helper: PROBLEM https://judge.yosupo.jp/problem/assignment
#include "../../../Graph/MinCostFlow.hpp"

#include <iostream>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    int n;
    std::cin >> n;
    const int s = 2 * n, t = s + 1;
    MinCostFlow<int, long long> g(t + 1);
    g.reserve(n * n + 2 * n);
    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < n; ++j) {
            int cost;
            std::cin >> cost;
            g.add_edge(i, n + j, 1, cost);
        }
    }
    for (int i = 0; i < n; ++i) {
        g.add_edge(s, i, 1, 0);
        g.add_edge(n + i, t, 1, 0);
    }
    std::cout << g.flow(s, t, n).second << '\n';
    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < n; ++j) {
            if (g.get_edge(i * n + j).flow) {
                std::cout << j << (i + 1 == n ? '\n' : ' ');
                break;
            }
        }
    }
}
