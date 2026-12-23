// verification-helper: PROBLEM https://judge.yosupo.jp/problem/enumerate_palindromes
#include "../../../String/Manacher.hpp"
#include <iostream>
#include <string>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    std::string s;
    std::cin >> s;
    const auto a = manacher(s);
    for (int i = 0; i < int(a.size()); ++i) std::cout << (i ? " " : "") << a[i];
    std::cout << '\n';
}
