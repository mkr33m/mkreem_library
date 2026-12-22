// verification-helper: PROBLEM https://judge.yosupo.jp/problem/suffixarray
#include <iostream>
#include <string>
#include "../../../String/SuffixArray.hpp"

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    std::string s;
    std::cin >> s;
    const auto sa = suffix_array(s);
    for (std::size_t i = 0; i < sa.size(); ++i) {
        std::cout << sa[i] << (i + 1 == sa.size() ? '\n' : ' ');
    }
}
