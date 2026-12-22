// verification-helper: PROBLEM https://judge.yosupo.jp/problem/longest_common_substring
#include <iostream>
#include <string>
#include "../../../String/GeneralizedSuffixArray.hpp"

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    std::string s, t;
    std::cin >> s >> t;
    const auto [i, j, len] = longest_common_substring(s, t);
    std::cout << i << ' ' << i + len << ' ' << j << ' ' << j + len << '\n';
}
