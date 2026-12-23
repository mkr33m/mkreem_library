// verification-helper: PROBLEM https://judge.yosupo.jp/problem/minimum_spanning_tree
#include "../../../Graph/Graph.hpp"

#include <iostream>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    int n, m;
    std::cin >> n >> m;
    Graph<long long> g(n);
    g.read(m, true, false, 0);
    auto forest = g.minimum_spanning_forest();
    std::cout << forest.cost << '\n';
    for (int i = 0; i < n - 1; ++i) {
        if (i) std::cout << ' ';
        std::cout << forest.edge_ids[i];
    }
    std::cout << '\n';
}
