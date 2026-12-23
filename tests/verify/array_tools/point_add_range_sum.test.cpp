// verification-helper: PROBLEM https://judge.yosupo.jp/problem/point_add_range_sum
#include <algorithm>
#include <iostream>
#include <vector>
#include "../../../DataStructure/FenwickTree.hpp"

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n, q;
    std::cin >> n >> q;
    std::vector<long long> a(n);
    for (auto& x : a) std::cin >> x;
    FenwickTree<long long> bit(a);
    while (q--) {
        int t, x, y;
        std::cin >> t >> x >> y;
        if (t == 0) bit.add(x, y);
        else std::cout << bit.sum(x, y) << '\n';
    }
}
