// verification-helper: PROBLEM https://atcoder.jp/contests/abc357/tasks/abc357_e
#include <iostream>
#include <vector>
#include "../../../Graph/DynamicFunctionalGraph.hpp"

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n;
    std::cin >> n;
    DynamicFunctionalGraph<> graph(std::vector<int>(n, -1));
    for (int v = 0; v < n; ++v) {
        int to;
        std::cin >> to;
        graph.set_next(v, to - 1);
    }
    long long pairs = 0;
    for (int v = 0; v < n; ++v) pairs += graph.orbit_size(v);
    std::cout << pairs << '\n';
}
