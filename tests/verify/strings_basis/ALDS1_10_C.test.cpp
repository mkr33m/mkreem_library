// verification-helper: PROBLEM https://judge.u-aizu.ac.jp/onlinejudge/description.jsp?id=ALDS1_10_C
#include "../../../String/LCS.hpp"
#include <iostream>
#include <string>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int q;
    std::cin >> q;
    while (q--) {
        std::string s, t;
        std::cin >> s >> t;
        std::cout << lcs_length(s, t) << '\n';
    }
}
