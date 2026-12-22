// verification-helper: PROBLEM https://atcoder.jp/contests/abc308/tasks/abc308_g
#include <iostream>
#include "../../../DataStructure/BinaryTrie.hpp"

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int q;
    std::cin >> q;
    BinaryTrie<unsigned, 30, true> trie;
    trie.reserve(q);
    while (q--) {
        int type;
        std::cin >> type;
        if (type == 3) {
            std::cout << trie.min_pair_xor() << '\n';
        } else {
            unsigned x;
            std::cin >> x;
            if (type == 1) trie.insert(x);
            else trie.erase(x);
        }
    }
}
