// verification-helper: PROBLEM https://judge.yosupo.jp/problem/zalgorithm
#include <iostream>
#include <string>

#include "../../../String/RollingHash.hpp"

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    std::string s;
    std::cin >> s;
    const ForwardRollingHash text(s);
    for (int i = 0; i < text.size(); ++i) std::cout << (i ? " " : "") << text.lcp(0, i);
    std::cout << '\n';
}
