// verification-helper: PROBLEM https://atcoder.jp/contests/abc348/tasks/abc348_e
#include "../../../DataStructure/RerootingDP.hpp"
#include "../../../Graph/Graph.hpp"

#include <algorithm>
#include <iostream>
#include <vector>

struct State {
    long long weight, sum;
};

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    int n;
    std::cin >> n;
    Graph<> tree(n);
    tree.read(n - 1);
    std::vector<long long> c(n);
    for (auto& x : c) {
        std::cin >> x;
    }

    const auto merge = [](State a, State b) {
        return State{a.weight + b.weight, a.sum + b.sum};
    };
    const auto inverse = [](State x) { return State{-x.weight, -x.sum}; };
    const RerootingDP dp(tree, rerooting_group(merge, inverse),
        [](State x, const auto&) { return State{x.weight, x.sum + x.weight}; },
        [&](State x, int v) { return State{x.weight + c[v], x.sum}; },
        State{0, 0});
    long long answer = dp[0].sum;
    for (const auto& x : dp) {
        answer = std::min(answer, x.sum);
    }
    std::cout << answer << '\n';
}
