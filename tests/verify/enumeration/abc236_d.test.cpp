// verification-helper: PROBLEM https://atcoder.jp/contests/abc236/tasks/abc236_d
#include <algorithm>
#include <iostream>
#include "../../../Algorithm/combinatorial_enumeration.hpp"

int main() {
    int m, score[16][16]{};
    std::cin >> m;
    for (int i = 0; i < 2 * m; ++i)
        for (int j = i + 1; j < 2 * m; ++j) std::cin >> score[i][j];
    int value = 0, best = 0;
    auto toggle = [&](int x, int y) { value ^= score[x][y]; };
    for_each_pairing(2 * m, toggle, toggle, [&](const auto&) {
        best = std::max(best, value);
    });
    std::cout << best << '\n';
}
