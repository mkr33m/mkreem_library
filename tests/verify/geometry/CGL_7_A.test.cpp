// verification-helper: PROBLEM https://judge.u-aizu.ac.jp/onlinejudge/description.jsp?id=CGL_7_A
#include "aoj_io.hpp"

using namespace geom;
using namespace aoj_geometry;

int main() {
    setup_io();
    Circle a = read_circle(), b = read_circle();
    using R = CircleRelation;
    int count = 0;
    switch (circle_relation(a, b)) {
        case R::CONTAINED:  count = 0; break;
        case R::INTERNALLY_TANGENT: count = 1; break;
        case R::SECANT: count = 2; break;
        case R::EXTERNALLY_TANGENT: count = 3; break;
        case R::SEPARATE: count = 4; break;
        case R::COINCIDENT: assert(false); break;
    }
    std::cout << count << '\n';
}
