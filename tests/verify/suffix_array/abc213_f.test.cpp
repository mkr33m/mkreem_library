// verification-helper: PROBLEM https://atcoder.jp/contests/abc213/tasks/abc213_f
#include <iostream>
#include <string>
#include "../../../String/SuffixArray.hpp"

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n;
    std::string s;
    std::cin >> n >> s;
    const SuffixArray sa(s);
    for (long long sum : sa.lcp_sums()) {
        std::cout << sum << '\n';
    }
}
