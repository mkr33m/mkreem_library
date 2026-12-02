// verification-helper: PROBLEM https://judge.u-aizu.ac.jp/onlinejudge/description.jsp?id=CGL_7_G
// verification-helper: ERROR 0.00001
#include "aoj_io.hpp"

using namespace geom;
using namespace aoj_geometry;

int main() {
    setup_io();
    Circle a = read_circle(), b = read_circle();
    std::vector<Point> contacts;
    for (Line tangent : common_tangents(a, b)) contacts.push_back(tangent.a);
    std::sort(contacts.begin(), contacts.end(), by_xy);
    for (Point contact : contacts) print_point(contact);
}
