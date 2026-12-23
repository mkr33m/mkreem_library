// verification-helper: PROBLEM https://judge.u-aizu.ac.jp/onlinejudge/description.jsp?id=ALDS1_4_C
#include <iostream>
#include <string>
#include "../../../String/SparseTrie.hpp"

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n;
    std::cin >> n;
    SparseTrie<> dict;
    std::string op, s;
    while (n--) {
        std::cin >> op >> s;
        if (op == "insert") dict.insert(s);
        else std::cout << (dict.contains(s) ? "yes" : "no") << '\n';
    }
}
