// verification-helper: PROBLEM https://judge.yosupo.jp/problem/set_xor_min
#include <iostream>
#include "../../../DataStructure/BinaryTrie.hpp"

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int q;
    std::cin >> q;
    BinaryTrie<unsigned, 30> trie;
    trie.reserve(q);
    while (q--) {
        int type;
        unsigned x;
        std::cin >> type >> x;
        if (type == 0) trie.insert_unique(x);
        else if (type == 1) trie.erase(x);
        else std::cout << trie.min_xor(x) << '\n';
    }
}
