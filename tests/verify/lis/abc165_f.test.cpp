// verification-helper: PROBLEM https://atcoder.jp/contests/abc165/tasks/abc165_f
#include <iostream>
#include <vector>
#include "../../../Algorithm/RollbackLIS.hpp"

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n;
    std::cin >> n;
    std::vector<int> a(n), ans(n);
    for (int& x : a) std::cin >> x;
    std::vector<std::vector<int>> g(n);
    for (int i = 1; i < n; ++i) {
        int u, v;
        std::cin >> u >> v;
        --u;
        --v;
        g[u].push_back(v);
        g[v].push_back(u);
    }
    // 深い木でも再帰しない。~v は頂点 v から戻る操作。
    RollbackLIS<int> lis;
    lis.reserve(n);
    std::vector<std::pair<int, int>> stack{{0, -1}};
    while (!stack.empty()) {
        auto [v, parent] = stack.back();
        stack.pop_back();
        if (v < 0) {
            lis.pop();
            continue;
        }
        lis.push(a[v]);
        ans[v] = lis.length();
        stack.emplace_back(~v, parent);
        for (int u : g[v]) if (u != parent) stack.emplace_back(u, v);
    }
    for (int x : ans) std::cout << x << '\n';
}
