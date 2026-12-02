// verification-helper: PROBLEM https://judge.yosupo.jp/problem/furthest_pair
#include "../../../Geometry/geometry_integer.hpp"

#include <iostream>

using namespace geom_int;

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int t;
    std::cin >> t;
    while (t--) {
        int n;
        std::cin >> n;
        Polygon points(n);
        for (auto& p : points) std::cin >> p.x >> p.y;
        auto [i, j] = farthest_pair(points).value();
        std::cout << i << ' ' << j << '\n';
    }
}
