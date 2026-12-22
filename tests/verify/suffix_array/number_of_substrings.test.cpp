// verification-helper: PROBLEM https://judge.yosupo.jp/problem/number_of_substrings
#include <iostream>
#include <string>
#include "../../../String/SuffixArray.hpp"

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    std::string s;
    std::cin >> s;
    const SuffixArray sa(s);
    std::cout << sa.count_distinct_substrings() << '\n';
}
