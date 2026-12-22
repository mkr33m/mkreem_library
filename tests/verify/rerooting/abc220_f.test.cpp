// verification-helper: PROBLEM https://atcoder.jp/contests/abc220/tasks/abc220_f
#include "../../../DataStructure/RerootingDP.hpp"
#include "../../../Graph/Graph.hpp"

#include <iostream>

struct State {
    long long count, sum;

    State operator+(State b) const { return {count + b.count, sum + b.sum}; }
    State operator-(State b) const { return {count - b.count, sum - b.sum}; }
};

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    int n;
    std::cin >> n;
    Graph<> tree(n);
    tree.read(n - 1);

    const RerootingDP dp(tree, rerooting_sum<State>(),
        [](State x, const auto&) { return State{x.count, x.sum + x.count}; },
        [](State x, int) { return State{x.count + 1, x.sum}; },
        State{0, 0});
    for (int v = 0; v < n; ++v) {
        std::cout << dp[v].sum << '\n';
    }
}
