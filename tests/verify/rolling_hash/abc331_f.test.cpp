// verification-helper: PROBLEM https://atcoder.jp/contests/abc331/tasks/abc331_f
#include <iostream>
#include <string>

#include "../../../String/DynamicRollingHash.hpp"

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n, q;
    std::string s;
    std::cin >> n >> q >> s;
    DoubleDynamicRollingHash text(s);
    while (q--) {
        int type, l;
        std::cin >> type >> l;
        if (type == 1) {
            char c;
            std::cin >> c;
            text.set(l - 1, c);
        } else {
            int r;
            std::cin >> r;
            std::cout << (text.is_palindrome(l - 1, r) ? "Yes" : "No") << '\n';
        }
    }
}
