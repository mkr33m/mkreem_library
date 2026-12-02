// verification-helper: PROBLEM https://judge.u-aizu.ac.jp/onlinejudge/description.jsp?id=CGL_1_C
#include "aoj_io.hpp"

using namespace geom;
using namespace aoj_geometry;

int main() {
    setup_io();
    Line l = read_line();
    int q;
    std::cin >> q;
    const char* names[] = {"ONLINE_BACK", "CLOCKWISE", "", "COUNTER_CLOCKWISE",
                           "ONLINE_FRONT", "ON_SEGMENT"};
    while (q--) std::cout << names[ccw(l.a, l.b, read_point()) + 2] << '\n';
}
