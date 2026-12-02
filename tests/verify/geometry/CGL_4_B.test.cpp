// verification-helper: PROBLEM https://judge.u-aizu.ac.jp/onlinejudge/description.jsp?id=CGL_4_B
// verification-helper: ERROR 0.000001
#include "aoj_io.hpp"

using namespace geom;
using namespace aoj_geometry;

int main() {
    setup_io();
    std::cout << convex_diameter(read_polygon()) << '\n';
}
