// verification-helper: PROBLEM https://judge.yosupo.jp/problem/sort_points_by_argument
#include "../../../Geometry/ArgSort.hpp"

#include <iostream>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n;
    std::cin >> n;
    std::vector<std::pair<int, int>> points(n);
    for (auto& [x, y] : points) std::cin >> x >> y;
    arg_sort_atan2(points);
    for (auto [x, y] : points) std::cout << x << ' ' << y << '\n';
}
