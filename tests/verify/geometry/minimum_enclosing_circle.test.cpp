// verification-helper: PROBLEM https://judge.yosupo.jp/problem/minimum_enclosing_circle
#include "../../../Geometry/geometry_integer.hpp"

#include "checker_io.hpp"

using namespace geom_int;

int main() {
    CheckerIO io;
    Polygon points(io.read<false>());
    for (auto& p : points) p = {io.read<false>(), io.read<false>()};
    auto circle = minimum_enclosing_circle(points).value();
    CirclePredicate classify(circle);
    for (Point p : points) io.put(classify(p) == BOUNDARY ? '1' : '0');
    io.put('\n');
}
