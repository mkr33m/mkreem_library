// verification-helper: PROBLEM https://atcoder.jp/contests/abc038/tasks/abc038_d
#include <iostream>
#include <vector>
#include "../../../Algorithm/LIS.hpp"

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n;
    std::cin >> n;
    std::vector<std::pair<int, int>> boxes(n);
    for (auto& [x, y] : boxes) std::cin >> x >> y;
    std::cout << lis_2d_length(boxes) << '\n';
}
