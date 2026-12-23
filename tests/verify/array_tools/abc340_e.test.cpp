// verification-helper: PROBLEM https://atcoder.jp/contests/abc340/tasks/abc340_e
#include <algorithm>
#include <iostream>
#include <vector>
#include "../../../DataStructure/FenwickTree.hpp"

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n, m;
    std::cin >> n >> m;
    std::vector<long long> a(n);
    for (auto& x : a) std::cin >> x;
    RangeAddFenwick<long long> bit(a);
    while (m--) {
        int b;
        std::cin >> b;
        long long x = bit.get(b);
        bit.add(b, -x);
        bit.add(0, n, x / n);
        int end = b + 1 + x % n;
        bit.add(b + 1, std::min(n, end), 1);
        if (end > n) bit.add(0, end - n, 1);
    }
    for (int i = 0; i < n; ++i) std::cout << (i ? " " : "") << bit.get(i);
    std::cout << '\n';
}
