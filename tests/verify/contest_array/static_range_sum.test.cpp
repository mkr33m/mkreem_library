// verification-helper: PROBLEM https://judge.yosupo.jp/problem/static_range_sum
#include "../../../DataStructure/PrefixSum.hpp"
#include <iostream>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n, q;
    std::cin >> n >> q;
    std::vector<int> a(n);
    for (auto& x : a) std::cin >> x;
    PrefixSum<long long> sum(a);
    while (q--) {
        int l, r;
        std::cin >> l >> r;
        std::cout << sum.sum(l, r) << '\n';
    }
}
