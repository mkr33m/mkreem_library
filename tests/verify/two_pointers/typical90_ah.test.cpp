// verification-helper: PROBLEM https://atcoder.jp/contests/typical90/tasks/typical90_ah
#include "../../../Algorithm/TwoPointers.hpp"
#include <iostream>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n, k;
    std::cin >> n >> k;
    std::vector<int> a(n);
    for (auto& x : a) std::cin >> x;
    auto [l, r] = longest_subarray(max_right_at_most_k(a, k));
    std::cout << r - l << '\n';
}
