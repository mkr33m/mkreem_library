// verification-helper: PROBLEM https://judge.yosupo.jp/problem/predecessor_problem
#include <algorithm>
#include <iostream>
#include <string>
#include <vector>
#include "../../../DataStructure/BinaryTrie.hpp"

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n, q;
    std::cin >> n >> q;
    BinaryTrie<int, 24> trie;
    {
        std::string t;
        std::cin >> t;
        std::vector<int> initial;
        initial.reserve(n);
        for (int i = 0; i < n; ++i) {
            if (t[i] == '1') initial.push_back(i);
        }
        trie.reserve(std::min(n, int(initial.size()) + q));
        trie.build_sorted(initial);
    }
    while (q--) {
        int type, k;
        std::cin >> type >> k;
        if (type == 0) trie.insert_unique(k);
        else if (type == 1) trie.erase(k);
        else if (type == 2) std::cout << trie.contains(k) << '\n';
        else if (type == 3) std::cout << trie.lower_bound(k).value_or(-1) << '\n';
        else std::cout << trie.floor(k).value_or(-1) << '\n';
    }
}
