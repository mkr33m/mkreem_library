// verification-helper: PROBLEM https://atcoder.jp/contests/abc340/tasks/abc340_e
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
        bit.set(b, 0);
        bit.add_periodic(b + 1, b + 1 + x, 1);
    }
    for (int i = 0; i < n; ++i) std::cout << (i ? " " : "") << bit.get(i);
    std::cout << '\n';
}
