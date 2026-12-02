// verification-helper: PROBLEM https://judge.u-aizu.ac.jp/onlinejudge/description.jsp?id=CGL_7_E
// verification-helper: ERROR 0.000001
#include "aoj_io.hpp"

using namespace geom;
using namespace aoj_geometry;

int main() {
    setup_io();
    Circle a = read_circle(), b = read_circle();
    print_two_intersections(cross_point(a, b));
}
