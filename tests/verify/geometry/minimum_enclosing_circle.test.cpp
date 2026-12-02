// verification-helper: PROBLEM https://judge.yosupo.jp/problem/minimum_enclosing_circle
#include "../../../Geometry/geometry_integer.hpp"

#include <iostream>

using namespace geom_int;

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n;
    std::cin >> n;
    Polygon points(n);
    for (auto& p : points) std::cin >> p.x >> p.y;
    auto circle = minimum_enclosing_circle(points).value();
    for (Point p : points) std::cout << (contains(circle, p) == BOUNDARY);
    std::cout << '\n';
}
