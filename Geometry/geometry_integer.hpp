#ifndef MKREEM_GEOMETRY_INTEGER_HPP
#define MKREEM_GEOMETRY_INTEGER_HPP

#include "detail/point_set.hpp"

#include <algorithm>
#include <array>
#include <cassert>
#include <cstdint>
#include <optional>
#include <random>
#include <utility>
#include <vector>

namespace geom_int {

using Wide = __int128_t;

struct Point {
    std::int64_t x = 0, y = 0;
};

inline bool operator==(Point a, Point b) { return a.x == b.x && a.y == b.y; }
inline bool operator!=(Point a, Point b) { return !(a == b); }
inline bool operator<(Point a, Point b) {
    return a.x != b.x ? a.x < b.x : a.y < b.y;
}

struct Segment { Point a, b; };
using Polygon = std::vector<Point>;
enum Containment { OUTSIDE = 0, BOUNDARY = 1, INSIDE = 2 };

inline Wide dot(Point a, Point b) {
    return Wide(a.x) * b.x + Wide(a.y) * b.y;
}

inline Wide cross(Point a, Point b) {
    return Wide(a.x) * b.y - Wide(a.y) * b.x;
}

inline Wide cross(Point a, Point b, Point c) {
    return (Wide(b.x) - a.x) * (Wide(c.y) - a.y)
        - (Wide(b.y) - a.y) * (Wide(c.x) - a.x);
}

inline Wide distance_squared(Point a, Point b) {
    Wide x = Wide(a.x) - b.x, y = Wide(a.y) - b.y;
    return x * x + y * y;
}

inline int orientation(Point a, Point b, Point c) {
    Wide det = cross(a, b, c);
    return (det > 0) - (det < 0);
}

inline int ccw(Point a, Point b, Point c) {
    if (int turn = orientation(a, b, c); turn != 0) return turn;
    Wide ux = Wide(b.x) - a.x, uy = Wide(b.y) - a.y;
    Wide vx = Wide(c.x) - a.x, vy = Wide(c.y) - a.y;
    if (ux * vx + uy * vy < 0) return -2;
    if (distance_squared(a, b) < distance_squared(a, c)) return 2;
    return 3;
}

inline bool is_intersect(const Segment& s, Point p) {
    return orientation(s.a, s.b, p) == 0
        && std::min(s.a.x, s.b.x) <= p.x && p.x <= std::max(s.a.x, s.b.x)
        && std::min(s.a.y, s.b.y) <= p.y && p.y <= std::max(s.a.y, s.b.y);
}

inline bool is_intersect(Point p, const Segment& s) { return is_intersect(s, p); }

inline bool is_intersect(const Segment& s, const Segment& t) {
    int a = orientation(s.a, s.b, t.a), b = orientation(s.a, s.b, t.b);
    int c = orientation(t.a, t.b, s.a), d = orientation(t.a, t.b, s.b);
    return (a * b < 0 && c * d < 0)
        || (a == 0 && is_intersect(s, t.a)) || (b == 0 && is_intersect(s, t.b))
        || (c == 0 && is_intersect(t, s.a)) || (d == 0 && is_intersect(t, s.b));
}

inline Wide signed_area_twice(const Polygon& p) {
    Wide sum = 0;
    for (std::size_t i = 0, n = p.size(); i < n; ++i) {
        sum += cross(p[i], p[(i + 1) % n]);
    }
    return sum;
}

inline Wide area_twice(const Polygon& p) {
    Wide sum = signed_area_twice(p);
    return sum < 0 ? -sum : sum;
}

inline Containment contains(const Polygon& polygon, Point p) {
    bool inside = false;
    for (std::size_t i = 0, n = polygon.size(); i < n; ++i) {
        Point a = polygon[i], b = polygon[(i + 1) % n];
        if (is_intersect(Segment{a, b}, p)) return BOUNDARY;
        if (a.y > b.y) std::swap(a, b);
        if (a.y <= p.y && p.y < b.y && orientation(a, b, p) > 0) inside = !inside;
    }
    return inside ? INSIDE : OUTSIDE;
}

// 隣り合う 3 頂点が一直線上にない凸多角形。時計回り・反時計回りの両方に対応。
inline Containment convex_contains(const Polygon& hull, Point p) {
    if (hull.size() <= 2) return contains(hull, p);
    const Point o = hull.front();
    const int dir = orientation(o, hull[1], hull.back());
    auto side = [&](std::size_t i) { return dir * orientation(o, hull[i], p); };
    std::size_t l = 1, r = hull.size() - 1;
    const int a = side(l), b = side(r);
    if (a < 0 || b > 0) return OUTSIDE;
    if (!a) return is_intersect(Segment{o, hull[l]}, p) ? BOUNDARY : OUTSIDE;
    if (!b) return is_intersect(Segment{o, hull[r]}, p) ? BOUNDARY : OUTSIDE;
    while (r - l > 1) {
        std::size_t m = l + (r - l) / 2;
        if (side(m) >= 0) l = m;
        else r = m;
    }
    int turn = dir * orientation(hull[l], hull[r], p);
    return turn > 0 ? INSIDE : turn < 0 ? OUTSIDE : BOUNDARY;
}

namespace detail {

inline std::vector<int> hull_indices(const Polygon& p, bool keep_boundary) {
    return geometry_detail::hull_indices(static_cast<int>(p.size()),
        [&](int i, int j) { return p[i] < p[j]; },
        [&](int i, int j, int k) { return cross(p[i], p[j], p[k]); }, keep_boundary);
}

inline Wide edge_cross(Point a, Point b, Point c, Point d) {
    return (Wide(b.x) - a.x) * (Wide(d.y) - c.y) - (Wide(b.y) - a.y) * (Wide(d.x) - c.x);
}

} // namespace detail

inline Polygon convex_hull(const Polygon& p, bool keep_boundary = false) {
    Polygon hull;
    for (int i : detail::hull_indices(p, keep_boundary)) hull.push_back(p[i]);
    return hull;
}

inline std::optional<std::pair<int, int>> closest_pair(const Polygon& p) {
    return geometry_detail::closest_indices(static_cast<int>(p.size()),
        [&](int i) { return Wide(p[i].x); }, [&](int i) { return Wide(p[i].y); },
        [&](int i, int j) { return distance_squared(p[i], p[j]); });
}

inline std::optional<std::pair<int, int>> farthest_pair(const Polygon& p) {
    if (p.size() < 2) return std::nullopt;
    auto hull = detail::hull_indices(p, false);
    if (hull.size() == 1) return std::pair{0, 1};
    auto [a, b] = geometry_detail::diameter_indices(static_cast<int>(hull.size()),
        [&](int i, int j, int k, int l) {
            return detail::edge_cross(p[hull[i]], p[hull[j]], p[hull[k]], p[hull[l]]);
        },
        [&](int i, int j) { return distance_squared(p[hull[i]], p[hull[j]]); });
    return std::pair{hull[a], hull[b]};
}

// A singleton, a diameter, or three noncollinear points on the circle.
struct CircleSupport {
    std::array<Point, 3> points;
    int size;
};

inline Containment contains(const CircleSupport& circle, Point p) {
    const auto& [a, b, c] = circle.points;
    if (circle.size == 1) return a == p ? BOUNDARY : OUTSIDE;
    if (circle.size == 2) {
        // (a - p) ⋅ (b - p) is negative inside the circle of diameter ab.
        Wide value = (Wide(a.x) - p.x) * (Wide(b.x) - p.x)
            + (Wide(a.y) - p.y) * (Wide(b.y) - p.y);
        if (value == 0) return BOUNDARY;
        return value < 0 ? INSIDE : OUTSIDE;
    }
    int turn = orientation(a, b, c);
    assert(circle.size == 3 && turn != 0);
    Wide det = distance_squared(a, p) * cross(p, b, c)
        + distance_squared(b, p) * cross(p, c, a)
        + distance_squared(c, p) * cross(p, a, b);
    if (det == 0) return BOUNDARY;
    return (det > 0) == (turn > 0) ? INSIDE : OUTSIDE;
}

inline std::optional<CircleSupport> minimum_enclosing_circle(const Polygon& points,
                                                             unsigned seed = std::random_device{}()) {
    auto diameter = [](Point a, Point b) { return CircleSupport{{a, b, {}}, 2}; };
    return geometry_detail::enclosing_circle(points, seed,
        [](Point p) { return CircleSupport{{p, {}, {}}, 1}; }, diameter,
        [&](Point a, Point b, Point c) {
            if (orientation(a, b, c) == 0) {
                return geometry_detail::collinear_circle(a, b, c, distance_squared, diameter);
            }
            return CircleSupport{{a, b, c}, 3};
        },
        [](const CircleSupport& c, Point p) { return contains(c, p) == OUTSIDE; });
}

} // namespace geom_int

#endif // MKREEM_GEOMETRY_INTEGER_HPP
