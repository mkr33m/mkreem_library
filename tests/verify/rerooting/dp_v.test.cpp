// verification-helper: PROBLEM https://atcoder.jp/contests/dp/tasks/dp_v
#include "../../../DataStructure/RerootingDP.hpp"
#include "../../../Graph/Graph.hpp"

#include <iostream>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    int n;
    long long mod;
    std::cin >> n >> mod;
    Graph<> tree(n);
    tree.read(n - 1);

    const RerootingDP dp(tree,
        rerooting_commutative([mod](long long a, long long b) { return a * b % mod; }),
        [mod](long long value, const auto&) { return (value + 1) % mod; },
        [](long long value, int) { return value; },
        1LL);
    for (long long count : dp) {
        std::cout << count << '\n';
    }
}
