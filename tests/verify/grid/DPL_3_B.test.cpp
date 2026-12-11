// verification-helper: PROBLEM https://judge.u-aizu.ac.jp/onlinejudge/description.jsp?id=DPL_3_B
#include <iostream>

#include "../../../Algorithm/LargestRectangle.hpp"

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int h, w;
    std::cin >> h >> w;
    std::vector<std::vector<int>> tiles(h, std::vector<int>(w));
    for (auto& row : tiles) for (int& cell : row) std::cin >> cell;
    std::cout << largest_rectangle(tiles, [](int cell) { return cell == 0; }).area() << '\n';
}
