// verification-helper: PROBLEM https://judge.yosupo.jp/problem/range_kth_smallest
#include "../../../DataStructure/PersistentSegtree.hpp"
#include <algorithm>
#include <iostream>
#include <vector>

int merge_count(int a, int b) { return a + b; }
int zero() { return 0; }

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n, q;
    std::cin >> n >> q;
    std::vector<int> a(n);
    for (int& x : a) std::cin >> x;
    auto sorted = a;
    std::sort(sorted.begin(), sorted.end());
    sorted.erase(std::unique(sorted.begin(), sorted.end()), sorted.end());
    PersistentSegtree<int, merge_count, zero> seg(int(sorted.size()));
    for (int x : a) {
        int i = int(std::lower_bound(sorted.begin(), sorted.end(), x) - sorted.begin());
        seg.add(i, 1);
    }
    while (q--) {
        int l, r, k;
        std::cin >> l >> r >> k;
        std::cout << sorted[seg.kth(l, r, k)] << '\n';
    }
}
