// verification-helper: PROBLEM https://judge.yosupo.jp/problem/range_kth_smallest
#include <iostream>
#include <vector>
#include "../../../DataStructure/PersistentBinaryTrie.hpp"

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n, q;
    std::cin >> n >> q;
    std::vector<int> a(n);
    for (int& x : a) std::cin >> x;
    PersistentBinaryTrie<int, 30> trie(a);
    while (q--) {
        int l, r, k;
        std::cin >> l >> r >> k;
        std::cout << trie.range(l, r).kth_smallest(k) << '\n';
    }
}
