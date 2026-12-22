// verification-helper: PROBLEM https://judge.yosupo.jp/problem/static_range_count_distinct
#include <iostream>
#include <vector>
#include "../../../DataStructure/WaveletMatrix.hpp"

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n, q;
    std::cin >> n >> q;
    std::vector<int> a(n);
    for (int& x : a) std::cin >> x;
    RangeDistinct<int> distinct(a);
    while (q--) {
        int l, r;
        std::cin >> l >> r;
        std::cout << distinct.count(l, r) << '\n';
    }
}
