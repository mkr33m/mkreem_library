// verification-helper: PROBLEM https://atcoder.jp/contests/typical90/tasks/typical90_ab
#include <iostream>

#include "../../../DataStructure/Imos2D.hpp"

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n;
    std::cin >> n;
    Imos2D<int> imos(1000, 1000);
    for (int i = 0; i < n; ++i) {
        int lx, ly, rx, ry;
        std::cin >> lx >> ly >> rx >> ry;
        imos.add(ly, ry, lx, rx, 1);
    }
    std::vector<int> area(n + 1);
    for (const auto& row : imos.build()) {
        for (int covered : row) ++area[covered];
    }
    for (int k = 1; k <= n; ++k) std::cout << area[k] << '\n';
}
