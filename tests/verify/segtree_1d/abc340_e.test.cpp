// verification-helper: PROBLEM https://atcoder.jp/contests/abc340/tasks/abc340_e
#include "../../../DataStructure/DualSegtree.hpp"
#include <algorithm>
#include <iostream>
#include <vector>

long long add(long long a, long long b) { return a + b; }
long long zero() { return 0; }

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n, m;
    std::cin >> n >> m;
    std::vector<long long> a(n);
    for (auto& x : a) std::cin >> x;
    DualSegtree<long long, add, zero, true> seg(a);
    while (m--) {
        int b;
        std::cin >> b;
        long long stones = seg.get(b);
        seg.set(b, 0);
        seg.apply_all(stones / n);
        int end = b + 1 + stones % n;
        seg.apply(b + 1, std::min(n, end), 1);
        if (end > n) seg.apply(0, end - n, 1);
    }
    a = seg.materialize();
    for (int i = 0; i < n; ++i) std::cout << (i ? " " : "") << a[i];
    std::cout << '\n';
}
