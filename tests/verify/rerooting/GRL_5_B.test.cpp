// verification-helper: PROBLEM https://judge.u-aizu.ac.jp/onlinejudge/description.jsp?id=GRL_5_B
#include "../../../DataStructure/RerootingDP.hpp"
#include "../../../Graph/Graph.hpp"

#include <iostream>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    int n;
    std::cin >> n;
    Graph<long long> tree(n);
    tree.read(n - 1, true, false, 0);

    const RerootingDP dp(tree, rerooting_max<long long>(),
        [](long long height, const auto& edge) { return height + edge.cost; },
        [](long long height, int) { return height; },
        0LL);
    for (long long height : dp) {
        std::cout << height << '\n';
    }
}
