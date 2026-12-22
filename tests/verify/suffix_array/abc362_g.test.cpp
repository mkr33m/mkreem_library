// verification-helper: PROBLEM https://atcoder.jp/contests/abc362/tasks/abc362_g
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
        std::cout << sa.count(t) << '\n';
    }
}
