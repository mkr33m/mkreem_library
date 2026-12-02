// verification-helper: PROBLEM https://judge.u-aizu.ac.jp/onlinejudge/description.jsp?id=CGL_7_B
// verification-helper: ERROR 0.000001
#include "aoj_io.hpp"

using namespace geom;
using namespace aoj_geometry;

int main() {
    setup_io();
    Point a = read_point(), b = read_point(), c = read_point();
    print_circle(incircle(a, b, c));
}
