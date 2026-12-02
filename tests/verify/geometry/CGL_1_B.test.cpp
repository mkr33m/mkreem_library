// verification-helper: PROBLEM https://judge.u-aizu.ac.jp/onlinejudge/description.jsp?id=CGL_1_B
// verification-helper: ERROR 1e-8
#include "aoj_io.hpp"

using namespace geom;
using namespace aoj_geometry;

int main() {
    setup_io();
    Line l = read_line();
    int q;
    std::cin >> q;
    while (q--) print_point(reflection(l, read_point()));
}
