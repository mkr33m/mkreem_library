// verification-helper: PROBLEM https://judge.u-aizu.ac.jp/onlinejudge/description.jsp?id=ITP1_9_D
#include <iostream>
#include <string>

#include "../../../String/EditableRollingHash.hpp"

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    std::string s;
    int q;
    std::cin >> s >> q;
    EditableRollingHash text(s);
    while (q--) {
        std::string op;
        int l, r;
        std::cin >> op >> l >> r;
        ++r;
        if (op == "print") {
            for (int i = l; i < r; ++i) std::cout << static_cast<char>(text.get(i, i + 1));
            std::cout << '\n';
        } else if (op == "reverse") {
            text.reverse(l, r);
        } else {
            std::string replacement;
            std::cin >> replacement;
            text.erase(l, r);
            text.insert(l, replacement);
        }
    }
}
