// verification-helper: PROBLEM https://judge.u-aizu.ac.jp/onlinejudge/description.jsp?id=CGL_7_H
// verification-helper: ERROR 0.00001
#include "aoj_io.hpp"

using namespace geom;
using namespace aoj_geometry;

int main() {
    setup_io();
    int n;
    ld radius;
    std::cin >> n >> radius;
    Polygon p(n);
    for (auto& v : p) v = read_point();
    std::cout << intersection_area(Circle(Point(), radius), p) << '\n';
}
