// verification-helper: PROBLEM https://judge.u-aizu.ac.jp/onlinejudge/description.jsp?id=CGL_7_D
// verification-helper: ERROR 0.000001
#include "aoj_io.hpp"

using namespace geom;
using namespace aoj_geometry;

int main() {
    setup_io();
    Circle c = read_circle();
    int q;
    std::cin >> q;
    while (q--) print_two_intersections(cross_point(c, read_line()));
}
