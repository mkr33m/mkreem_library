// verification-helper: PROBLEM https://judge.u-aizu.ac.jp/onlinejudge/description.jsp?id=CGL_4_C
// verification-helper: ERROR 0.00001
#include "aoj_io.hpp"

using namespace geom;
using namespace aoj_geometry;

int main() {
    setup_io();
    Polygon p = read_polygon();
    int q;
    std::cin >> q;
    while (q--) std::cout << area(convex_cut(p, read_line())) << '\n';
}
