// verification-helper: PROBLEM https://judge.u-aizu.ac.jp/onlinejudge/description.jsp?id=ALDS1_14_D
#include <iostream>
#include <string>
#include "../../../String/SuffixArray.hpp"

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    std::string s, t;
    int q;
    std::cin >> s >> q;
    const SuffixArray sa(s);
    while (q--) {
        std::cin >> t;
        std::cout << sa.contains(t) << '\n';
    }
}
