// verification-helper: PROBLEM https://atcoder.jp/contests/abc296/tasks/abc296_g
#include "../../../Geometry/geometry_integer.hpp"
#include <iostream>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n, q;
    std::cin >> n;
    geom_int::Polygon hull(n);
    for (auto& p : hull) std::cin >> p.x >> p.y;
    std::cin >> q;
    while (q--) {
        geom_int::Point p;
        std::cin >> p.x >> p.y;
        auto where = geom_int::convex_contains(hull, p);
        std::cout << (where == geom_int::INSIDE ? "IN" : where == geom_int::OUTSIDE ? "OUT" : "ON") << '\n';
    }
}
