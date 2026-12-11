// verification-helper: PROBLEM https://judge.u-aizu.ac.jp/onlinejudge/description.jsp?id=ALDS1_14_C
#include <iostream>

#include "../../../String/RollingHash2D.hpp"

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int h, w, r, c;
    std::cin >> h >> w;
    std::vector<std::string> image(h);
    for (auto& row : image) std::cin >> row;
    std::cin >> r >> c;
    std::vector<std::string> pattern(r);
    for (auto& row : pattern) std::cin >> row;
    const RollingHash2D hash(image), needle(pattern);
    for (const auto& [i, j] : hash.find_all(needle)) std::cout << i << ' ' << j << '\n';
}
