#ifndef MKREEM_AOJ_GEOMETRY_IO_HPP
#define MKREEM_AOJ_GEOMETRY_IO_HPP

#include "../../../Geometry/geometry.hpp"

#include <iomanip>
#include <iostream>

namespace aoj_geometry {

using geom::Circle;
using geom::Line;
using geom::Point;
using geom::Polygon;
using geom::Segment;

inline void setup_io() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    std::cout << std::fixed << std::setprecision(16);
}

inline Point read_point() {
    ld x, y;
    std::cin >> x >> y;
    return Point(x, y);
}

inline Line read_line() {
    Point a = read_point(), b = read_point();
    return Line(a, b);
}

inline Segment read_segment() {
    Point a = read_point(), b = read_point();
    return Segment(a, b);
}

inline Circle read_circle() {
    Point center = read_point();
    ld radius;
    std::cin >> radius;
    return Circle(center, radius);
}

inline Polygon read_polygon() {
    int n;
    std::cin >> n;
    Polygon points(n);
    for (auto& p : points) p = read_point();
    return points;
}

inline bool by_xy(Point a, Point b) {
    if (a.real() != b.real()) return a.real() < b.real();
    return a.imag() < b.imag();
}

inline void print_point(Point p) {
    std::cout << p.real() << ' ' << p.imag() << '\n';
}

inline void print_two_intersections(std::vector<Point> points) {
    std::sort(points.begin(), points.end(), by_xy);
    std::cout << points.front().real() << ' ' << points.front().imag() << ' '
              << points.back().real() << ' ' << points.back().imag() << '\n';
}

inline void print_circle(Circle c) {
    std::cout << c.p.real() << ' ' << c.p.imag() << ' ' << c.r << '\n';
}

} // namespace aoj_geometry

#endif
