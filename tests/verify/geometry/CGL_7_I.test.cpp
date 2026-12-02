// verification-helper: PROBLEM https://judge.u-aizu.ac.jp/onlinejudge/description.jsp?id=CGL_7_I
// verification-helper: ERROR 0.000001
#include "aoj_io.hpp"

using namespace geom;
using namespace aoj_geometry;

int main() {
    setup_io();
    Circle a = read_circle(), b = read_circle();
    std::cout << intersection_area(a, b) << '\n';
}
