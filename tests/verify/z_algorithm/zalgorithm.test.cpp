// verification-helper: PROBLEM https://judge.yosupo.jp/problem/zalgorithm
#include "../../../String/ZAlgorithm.hpp"
#include <iostream>
#include <string>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    std::string s;
    std::cin >> s;
    const auto z = z_algorithm(s);
    for (int i = 0; i < int(z.size()); ++i) std::cout << (i ? " " : "") << z[i];
    std::cout << '\n';
}
