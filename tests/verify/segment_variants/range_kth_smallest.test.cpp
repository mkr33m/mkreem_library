// verification-helper: PROBLEM https://judge.yosupo.jp/problem/range_kth_smallest
#include "../../../Algorithm/Compression.hpp"
#include "../../../DataStructure/PersistentSegtree.hpp"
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
    auto [ids, sorted] = compress_with_values(a);
    PersistentSegtree<int, merge_count, zero> seg(int(sorted.size()));
    for (int i : ids) seg.add(i, 1);
    while (q--) {
        int l, r, k;
        std::cin >> l >> r >> k;
        std::cout << sorted[seg.kth(l, r, k)] << '\n';
    }
}
