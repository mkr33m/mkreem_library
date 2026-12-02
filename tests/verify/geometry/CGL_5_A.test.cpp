// verification-helper: PROBLEM https://judge.u-aizu.ac.jp/onlinejudge/description.jsp?id=CGL_5_A
// verification-helper: ERROR 0.000001
#include "aoj_io.hpp"

using namespace geom;
using namespace aoj_geometry;

int main() {
    setup_io();
    Polygon p = read_polygon();
    auto [i, j] = closest_pair(p).value();
    std::cout << distance(p[i], p[j]) << '\n';
}
