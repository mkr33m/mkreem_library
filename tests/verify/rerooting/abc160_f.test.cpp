// verification-helper: PROBLEM https://atcoder.jp/contests/abc160/tasks/abc160_f
#include "../../../DataStructure/RerootingDP.hpp"
#include "../../../Graph/Graph.hpp"

#include <iostream>
#include <vector>

struct State {
    int size;
    long long normalized;
};

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    int n;
    std::cin >> n;
    Graph<> tree(n);
    tree.read(n - 1);

    constexpr long long mod = 1000000007;
    std::vector<long long> inv(n + 1, 1);
    long long factorial = 1;
    for (int i = 2; i <= n; ++i) {
        inv[i] = mod - (mod / i) * inv[mod % i] % mod;
        factorial = factorial * i % mod;
    }

    // 通り数をサイズの階乗で割っておくと、子の列を混ぜる操作が積になる。
    const RerootingDP dp(tree,
        [](State a, State b) {
            return State{a.size + b.size, a.normalized * b.normalized % mod};
        },
        [](State x, const auto&) { return x; },
        [&](State x, int) {
            ++x.size;
            x.normalized = x.normalized * inv[x.size] % mod;
            return x;
        },
        State{0, 1});
    for (auto x : dp) {
        std::cout << x.normalized * factorial % mod << '\n';
    }
}
