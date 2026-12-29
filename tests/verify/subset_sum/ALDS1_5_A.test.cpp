// verification-helper: PROBLEM https://judge.u-aizu.ac.jp/onlinejudge/description.jsp?id=ALDS1_5_A
#include "../../../Algorithm/SubsetSum.hpp"
#include <algorithm>
#include <iostream>
#include <vector>

int main() {
    int n, q;
    std::cin >> n;
    std::vector<int> a(n);
    for (int& x : a) std::cin >> x;
    std::cin >> q;
    std::vector<int> targets(q);
    for (int& t : targets) std::cin >> t;
    if (targets.empty()) return 0;
    const auto dp = subset_sum(a, *std::max_element(targets.begin(), targets.end()));
    for (int t : targets) std::cout << (dp[t] ? "yes\n" : "no\n");
}
