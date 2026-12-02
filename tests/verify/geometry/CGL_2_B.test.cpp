// verification-helper: PROBLEM https://judge.u-aizu.ac.jp/onlinejudge/description.jsp?id=CGL_2_B
#include "aoj_io.hpp"

using namespace geom;
using namespace aoj_geometry;

int main() {
    setup_io();
    int q;
    std::cin >> q;
    while (q--) {
        Segment a = read_segment(), b = read_segment();
        std::cout << is_intersect(a, b) << '\n';
    }
}
