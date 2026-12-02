// verification-helper: PROBLEM https://judge.yosupo.jp/problem/static_convex_hull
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
        auto hull = convex_hull(points);
        std::cout << hull.size() << '\n';
        for (Point p : hull) std::cout << p.x << ' ' << p.y << '\n';
    }
}
