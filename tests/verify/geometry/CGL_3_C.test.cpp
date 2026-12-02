// verification-helper: PROBLEM https://judge.u-aizu.ac.jp/onlinejudge/description.jsp?id=CGL_3_C
#include "aoj_io.hpp"

using namespace geom;
using namespace aoj_geometry;

int main() {
    setup_io();
    Polygon p = read_polygon();
    int q;
    std::cin >> q;
    while (q--) std::cout << contains(p, read_point()) << '\n';
}
