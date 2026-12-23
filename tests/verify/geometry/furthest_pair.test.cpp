// verification-helper: PROBLEM https://judge.yosupo.jp/problem/furthest_pair
#include "../../../Geometry/geometry_integer.hpp"

#include "checker_io.hpp"

using namespace geom_int;

int main() {
    CheckerIO io;
    int t = io.read();
    Polygon points;
    while (t--) {
        points.resize(io.read());
        for (auto& p : points) p = {io.read(), io.read()};
        auto [i, j] = farthest_pair(points).value();
        io.write(i, ' ');
        io.write(j, '\n');
    }
}
