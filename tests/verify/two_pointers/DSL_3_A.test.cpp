// verification-helper: PROBLEM https://judge.u-aizu.ac.jp/onlinejudge/description.jsp?id=DSL_3_A
#include "../../../Algorithm/TwoPointers.hpp"
#include <iostream>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n;
    long long target;
    std::cin >> n >> target;
    std::vector<int> a(n);
    for (auto& x : a) std::cin >> x;
    long long sum = 0;
    auto [l, r] = shortest_subarray(n, [&] { return sum >= target; },
        [&](int i) { sum += a[i]; }, [&](int i) { sum -= a[i]; });
    std::cout << r - l << '\n'; // 該当なしなら (-1) - (-1) = 0。
}
