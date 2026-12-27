// verification-helper: PROBLEM https://atcoder.jp/contests/abc222/tasks/abc222_e
#include "../../../Graph/TreeImos.hpp"
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <numeric>
#include <vector>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n, m, k;
    std::cin >> n >> m >> k;
    std::vector<int> a(m);
    for (int& v : a) {
        std::cin >> v;
        --v;
    }
    Tree<> tree(n);
    tree.read_undirected();
    TreeImos<int> imos(tree);
    imos.add_walk(a);
    auto count = imos.edge_values();

    // R + B は通過回数の総和。R, B の小さい方を作る辺集合を数える。
    const int rest = std::accumulate(count.begin(), count.end(), 0) - std::abs(k);
    if (rest < 0 || rest % 2 != 0) {
        std::cout << 0 << '\n';
        return 0;
    }
    const int target = rest / 2;
    constexpr int mod = 998244353;
    std::vector<int> dp(target + 1);
    dp[0] = 1;
    std::sort(count.begin(), count.end());
    int limit = 0;
    for (int c : count) {
        if (c > target) break;
        limit = std::min(target, limit + c);
        for (int s = limit; s >= c; --s) {
            dp[s] += dp[s - c];
            if (dp[s] >= mod) dp[s] -= mod;
        }
    }
    std::cout << dp[target] << '\n';
}
