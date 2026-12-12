// verification-helper: PROBLEM https://judge.u-aizu.ac.jp/onlinejudge/description.jsp?id=ALDS1_14_C
#include <iostream>
#include <string>

#include "../../../String/DynamicRollingHash2D.hpp"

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

    const DynamicRollingHash2D grid(image);
    const auto target = RollingHash2D(pattern).all_hash();
    for (int i = 0; i + r <= h; ++i) {
        for (int j = 0; j + c <= w; ++j) {
            if (grid.get(i, i + r, j, j + c) == target) std::cout << i << ' ' << j << '\n';
        }
    }
}
