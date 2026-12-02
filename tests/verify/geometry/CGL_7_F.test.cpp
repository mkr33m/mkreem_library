// verification-helper: PROBLEM https://judge.u-aizu.ac.jp/onlinejudge/description.jsp?id=CGL_7_F
// verification-helper: ERROR 0.00001
#include "aoj_io.hpp"

using namespace geom;
using namespace aoj_geometry;

int main() {
    setup_io();
    Point p = read_point();
    auto contacts = tangent_points(read_circle(), p);
    std::sort(contacts.begin(), contacts.end(), by_xy);
    for (Point contact : contacts) print_point(contact);
}
