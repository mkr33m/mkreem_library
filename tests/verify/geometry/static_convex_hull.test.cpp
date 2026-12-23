// verification-helper: PROBLEM https://judge.yosupo.jp/problem/static_convex_hull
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
        auto hull = convex_hull(points);
        io.write(int(hull.size()), '\n');
        for (Point p : hull) {
            io.write(int(p.x), ' ');
            io.write(int(p.y), '\n');
        }
    }
}
