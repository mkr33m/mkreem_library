// verification-helper: PROBLEM https://judge.u-aizu.ac.jp/onlinejudge/description.jsp?id=CGL_4_A
#include "aoj_io.hpp"

using namespace geom;
using namespace aoj_geometry;

int main() {
    setup_io();
    Polygon hull = convex_hull(read_polygon(), true);
    auto first = std::min_element(hull.begin(), hull.end(), [](Point a, Point b) {
        if (a.imag() != b.imag()) return a.imag() < b.imag();
        return a.real() < b.real();
    });
    std::rotate(hull.begin(), first, hull.end());
    std::cout << hull.size() << '\n' << std::setprecision(0);
    for (Point p : hull) print_point(p);
}
