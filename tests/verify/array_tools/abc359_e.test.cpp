// verification-helper: PROBLEM https://atcoder.jp/contests/abc359/tasks/abc359_e
#include <algorithm>
#include <iostream>
#include <vector>
#include "../../../Algorithm/MonotonicStack.hpp"

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n;
    std::cin >> n;
    std::vector<int> h(n);
    for (int& x : h) std::cin >> x;
    auto prev = prev_greater(h);
    std::vector<long long> dp(n + 1);
    for (int i = 0; i < n; ++i) {
        dp[i + 1] = dp[prev[i] + 1] + 1LL * (i - prev[i]) * h[i];
        std::cout << (i ? " " : "") << dp[i + 1] + 1;
    }
    std::cout << '\n';
}
