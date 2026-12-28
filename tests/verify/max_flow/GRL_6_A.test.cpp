// verification-helper: PROBLEM https://judge.u-aizu.ac.jp/onlinejudge/description.jsp?id=GRL_6_A
#include "../../../Graph/MaxFlow.hpp"

#include <iostream>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    int n, m;
    std::cin >> n >> m;
    MaxFlow<long long> graph(n);
    graph.reserve(m);
    while (m--) {
        int u, v;
        long long cap;
        std::cin >> u >> v >> cap;
        graph.add_edge(u, v, cap);
    }
    std::cout << graph.flow(0, n - 1) << '\n';
}
