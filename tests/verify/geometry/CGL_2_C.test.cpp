// verification-helper: PROBLEM https://judge.u-aizu.ac.jp/onlinejudge/description.jsp?id=CGL_2_C
// verification-helper: ERROR 1e-8
#include "aoj_io.hpp"

using namespace geom;
using namespace aoj_geometry;

int main() {
    setup_io();
    int q;
    std::cin >> q;
    while (q--) {
        Segment a = read_segment(), b = read_segment();
        print_point(std::get<Point>(intersection(a, b)));
    }
}
