#ifndef H_Point
#define H_Point

#include "../Others/macros.hpp"
#include "detail/point_set.hpp"

#include <algorithm>
#include <cassert>
#include <cmath>
#include <complex>
#include <initializer_list>
#include <limits>
#include <optional>
#include <random>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>

namespace geom {

using Point = std::complex<ld>; // real = x, imag = y
using Polygon = std::vector<Point>;
inline constexpr ld EPS = 1e-7;

enum Ccw { ONLINE_BACK = -2, CLOCKWISE = -1, COUNTER_CLOCKWISE = 1,
           ONLINE_FRONT = 2, ON_SEGMENT = 3 };
enum Containment { OUTSIDE = 0, BOUNDARY = 1, INSIDE = 2 };

struct Line {
    Point a, b;
    Line() = default;
    Line(Point a, Point b) : a(a), b(b) {}

    // Ax + By = C
    Line(ld A, ld B, ld C) {
        assert(A != 0 || B != 0);
        if (std::abs(A) >= std::abs(B)) {
            a = Point(C / A, 0);
            b = a + Point(-B / A, 1);
        } else {
            a = Point(0, C / B);
            b = a + Point(1, -A / B);
        }
    }
};

struct Segment : Line {
    Segment() = default;
    Segment(Point a, Point b) : Line(a, b) {}
};

struct Circle {
    Point p;
    ld r = 0;
    Circle() = default;
    Circle(Point p, ld r) : p(p), r(std::max(0.0L, r)) {
        assert(r >= -EPS);
    }
};

inline bool equal(const ld& a, const ld& b) {
    return std::abs(a - b) < EPS;
}

inline ld dot(const Point& a, const Point& b) {
    return a.real() * b.real() + a.imag() * b.imag();
}

inline ld cross(const Point& a, const Point& b) {
    return a.real() * b.imag() - a.imag() * b.real();
}

inline Point rotate(const Point& p, const ld& theta) {
    return p * Point(std::cos(theta), std::sin(theta));
}

inline int ccw(const Point& p, Point q, Point r) {
    q -= p;
    r -= p;
    ld det = cross(q, r);
    if (det > EPS) return COUNTER_CLOCKWISE;
    if (det < -EPS) return CLOCKWISE;
    if (dot(q, r) < 0) return ONLINE_BACK;
    if (std::norm(q) < std::norm(r)) return ONLINE_FRONT;
    return ON_SEGMENT;
}

namespace detail {

inline constexpr ld roundoff = 8 * std::numeric_limits<ld>::epsilon();

inline bool lex_less(Point a, Point b) {
    if (a.real() != b.real()) return a.real() < b.real();
    return a.imag() < b.imag();
}

inline Point perpendicular(Point p) {
    return Point(-p.imag(), p.real());
}

inline int sign_of_difference(ld a, ld b) {
    ld tolerance = roundoff * (std::abs(a) + std::abs(b));
    return (a - b > tolerance) - (b - a > tolerance);
}

inline int cross_sign(Point a, Point b) {
    return sign_of_difference(a.real() * b.imag(), a.imag() * b.real());
}

inline int side(Point a, Point b, Point p) {
    return cross_sign(b - a, p - a);
}

template <class Points>
bool collinear_points(const Points& points) {
    if (points.size() <= 2) return true;
    // 辞書順の両端を選び、入力順によらず同じ基準で丸め誤差を判定する。
    const auto ends = std::minmax_element(points.begin(), points.end(), lex_less);
    return std::all_of(points.begin(), points.end(), [&](const Point& p) {
        return side(*ends.first, *ends.second, p) == 0;
    });
}

inline bool flat_forward_turn(Point a, Point b, Point c) {
    Point u = b - a, v = c - b;
    if (dot(u, v) <= 0) return false;
    // Account for rounding of the coordinates before subtracting nearby vertices.
    ld x_scale = std::max({std::abs(a.real()), std::abs(b.real()), std::abs(c.real())});
    ld y_scale = std::max({std::abs(a.imag()), std::abs(b.imag()), std::abs(c.imag())});
    ld tolerance = roundoff * (x_scale * (std::abs(u.imag()) + std::abs(v.imag()))
        + y_scale * (std::abs(u.real()) + std::abs(v.real())));
    return std::abs(cross(u, v)) <= tolerance;
}

inline int compare_lengths(ld a, ld b) {
    ld scale = std::max(std::abs(a), std::abs(b));
    ld tolerance = EPS * std::min(1.0L, scale) + roundoff * scale;
    return (a - b > tolerance) - (b - a > tolerance);
}

inline Point unique_line_intersection(const Line& s, const Line& t) {
    Point u = s.b - s.a, v = t.b - t.a;
    ld ratio = cross(t.a - s.a, v) / cross(u, v);
    return s.a + ratio * u;
}

} // namespace detail

inline Point projection(const Line& l, const Point& p) {
    if (l.a == l.b) return l.a;
    Point unit = (l.b - l.a) / std::abs(l.b - l.a);
    return l.a + dot(p - l.a, unit) * unit;
}

inline Point projection(const Segment& s, const Point& p) {
    return projection(static_cast<const Line&>(s), p);
}

inline Point reflection(const Line& l, const Point& p) {
    return p + 2.0L * (projection(l, p) - p);
}

inline Point refrection(const Line& l, const Point& p) {
    return reflection(l, p);
}

inline bool is_orthogonal(const Line& s, const Line& t) {
    if (s.a == s.b || t.a == t.b) return false;
    Point u = s.b - s.a, v = t.b - t.a;
    return detail::sign_of_difference(u.real() * v.real(), -u.imag() * v.imag()) == 0;
}

inline bool is_parallel(const Line& s, const Line& t) {
    if (s.a == s.b || t.a == t.b) return false;
    return detail::cross_sign(s.b - s.a, t.b - t.a) == 0;
}

inline bool is_collinear(const Polygon& points) {
    return detail::collinear_points(points);
}

inline bool is_collinear(std::initializer_list<Point> points) {
    return detail::collinear_points(points);
}

inline bool is_collinear(Point a, Point b, Point c) {
    return is_collinear({a, b, c});
}

template <class... Rest>
inline bool is_collinear(Point a, Point b, Point c, Point d, const Rest&... rest) {
    return is_collinear({a, b, c, d, rest...});
}

inline bool is_intersect(const Line& l, Point p) {
    if (l.a == l.b) return p == l.a;
    return detail::side(l.a, l.b, p) == 0;
}

inline bool is_intersect(const Segment& s, Point p) {
    return detail::side(s.a, s.b, p) == 0
        && std::min(s.a.real(), s.b.real()) <= p.real()
        && p.real() <= std::max(s.a.real(), s.b.real())
        && std::min(s.a.imag(), s.b.imag()) <= p.imag()
        && p.imag() <= std::max(s.a.imag(), s.b.imag());
}

using Intersection = std::variant<std::monostate, Point, Segment, Line>;

inline Intersection intersection(const Line& s, const Line& t) {
    if (s.a == s.b) {
        if (is_intersect(t, s.a)) return s.a;
        return {};
    }
    if (t.a == t.b) {
        if (is_intersect(s, t.a)) return t.a;
        return {};
    }
    if (!is_parallel(s, t)) return detail::unique_line_intersection(s, t);
    if (is_intersect(s, t.a) && is_intersect(s, t.b)
        && is_intersect(t, s.a) && is_intersect(t, s.b)) return t;
    return {};
}

inline Intersection intersection(const Line& l, const Segment& s) {
    if (l.a == l.b) {
        if (is_intersect(s, l.a)) return l.a;
        return {};
    }
    int a = detail::side(l.a, l.b, s.a), b = detail::side(l.a, l.b, s.b);
    if (a == 0 && b == 0 && s.a != s.b) return s;
    if (a == 0) return s.a;
    if (b == 0) return s.b;
    if (a != b) return detail::unique_line_intersection(l, s);
    return {};
}

inline Intersection intersection(const Segment& s, const Line& l) {
    return intersection(l, s);
}

inline Intersection intersection(const Segment& s, const Segment& t) {
    if (s.a == s.b || t.a == t.b) {
        if (s.a == s.b && is_intersect(t, s.a)) return s.a;
        if (t.a == t.b && is_intersect(s, t.a)) return t.a;
        return {};
    }
    int a = detail::side(s.a, s.b, t.a), b = detail::side(s.a, s.b, t.b);
    int c = detail::side(t.a, t.b, s.a), d = detail::side(t.a, t.b, s.b);
    if (a == 0 && b == 0 && c == 0 && d == 0) {
        auto [sa, sb] = std::minmax(s.a, s.b, detail::lex_less);
        auto [ta, tb] = std::minmax(t.a, t.b, detail::lex_less);
        Point lo = std::max(sa, ta, detail::lex_less);
        Point hi = std::min(sb, tb, detail::lex_less);
        if (detail::lex_less(hi, lo)) return {};
        if (lo == hi) return lo;
        return Segment(lo, hi);
    }
    if (a == 0 && is_intersect(s, t.a)) return t.a;
    if (b == 0 && is_intersect(s, t.b)) return t.b;
    if (c == 0 && is_intersect(t, s.a)) return s.a;
    if (d == 0 && is_intersect(t, s.b)) return s.b;
    if (a * b < 0 && c * d < 0) return detail::unique_line_intersection(s, t);
    return {};
}

inline bool is_intersect(const Line& s, const Line& t) {
    return !std::holds_alternative<std::monostate>(intersection(s, t));
}

inline bool is_intersect(const Line& l, const Segment& s) {
    return !std::holds_alternative<std::monostate>(intersection(l, s));
}

inline bool is_intersect(const Segment& s, const Line& l) {
    return is_intersect(l, s);
}

inline bool is_intersect(const Segment& s, const Segment& t) {
    return !std::holds_alternative<std::monostate>(intersection(s, t));
}

inline bool is_intersect(Point p, const Line& l) { return is_intersect(l, p); }
inline bool is_intersect(Point p, const Segment& s) { return is_intersect(s, p); }

inline Point cross_point(const Line& s, const Line& t) {
    auto result = intersection(s, t);
    if (auto p = std::get_if<Point>(&result)) return *p;
    if (std::holds_alternative<Line>(result)) return t.a;
    throw std::domain_error("the lines have no intersection");
}

inline Point cross_point(const Segment& s, const Segment& t) {
    auto result = intersection(s, t);
    if (auto p = std::get_if<Point>(&result)) return *p;
    if (auto overlap = std::get_if<Segment>(&result)) {
        return is_intersect(s, t.a) ? t.a : overlap->a;
    }
    return cross_point(static_cast<const Line&>(s), static_cast<const Line&>(t));
}

inline ld distance_squared(Point a, Point b) { return std::norm(a - b); }
inline ld distance(Point a, Point b) { return std::abs(a - b); }

inline ld distance(const Line& l, Point p) {
    if (l.a == l.b) return distance(l.a, p);
    Point unit = (l.b - l.a) / std::abs(l.b - l.a);
    return std::abs(cross(unit, p - l.a));
}

inline ld distance(const Segment& s, Point p) {
    if (s.a == s.b) return distance(s.a, p);
    ld length = distance(s.a, s.b);
    Point unit = (s.b - s.a) / length;
    ld along = dot(unit, p - s.a);
    if (along <= 0) return distance(s.a, p);
    if (along >= length) return distance(s.b, p);
    return std::abs(cross(unit, p - s.a));
}

inline ld distance(const Line& s, const Line& t) {
    if (is_intersect(s, t)) return 0;
    if (s.a == s.b) return distance(t, s.a);
    return distance(s, t.a);
}

inline ld distance(const Line& l, const Segment& s) {
    if (is_intersect(l, s)) return 0;
    if (l.a == l.b) return distance(s, l.a);
    return std::min(distance(l, s.a), distance(l, s.b));
}

inline ld distance(const Segment& s, const Segment& t) {
    if (is_intersect(s, t)) return 0;
    return std::min({distance(s, t.a), distance(s, t.b), distance(t, s.a), distance(t, s.b)});
}

inline ld distance(Point p, const Line& l) { return distance(l, p); }
inline ld distance(Point p, const Segment& s) { return distance(s, p); }
inline ld distance(const Segment& s, const Line& l) { return distance(l, s); }

inline ld signed_area(const Polygon& p) {
    ld sum = 0;
    for (std::size_t i = 2; i < p.size(); ++i) {
        sum += cross(p[i - 1] - p[0], p[i] - p[0]);
    }
    return sum / 2;
}

inline ld area(const Polygon& p) { return std::abs(signed_area(p)); }

inline ld perimeter(const Polygon& p) {
    ld sum = 0;
    for (std::size_t i = 0; i < p.size(); ++i) {
        sum += distance(p[i], p[(i + 1) % p.size()]);
    }
    return sum;
}

inline bool is_convex(const Polygon& p) {
    if (p.size() < 3) return true;
    std::size_t n = p.size();
    while (n > 0 && p[n - 1] == p.front()) --n;
    if (n == 0) return true;
    Point previous = p[n - 1], current = p.front();
    int direction = 0;
    for (std::size_t i = 1; i <= n; ++i) {
        Point next = p[i % n];
        if (current == next) continue;
        int turn = detail::flat_forward_turn(previous, current, next)
            ? 0 : detail::side(previous, current, next);
        previous = current;
        current = next;
        if (turn == 0) continue;
        if (direction != 0 && turn != direction) return false;
        direction = turn;
    }
    return true;
}

inline Containment contains(const Polygon& polygon, Point p) {
    bool inside = false;
    for (std::size_t i = 0, n = polygon.size(); i < n; ++i) {
        Point a = polygon[i], b = polygon[(i + 1) % n];
        if (is_intersect(Segment(a, b), p)) return BOUNDARY;
        if (a.imag() > b.imag()) std::swap(a, b);
        if (a.imag() <= p.imag() && p.imag() < b.imag() && detail::side(a, b, p) > 0) {
            inside = !inside;
        }
    }
    return inside ? INSIDE : OUTSIDE;
}

namespace detail {

inline std::vector<int> hull_indices(const Polygon& p, bool keep_boundary) {
    return geometry_detail::hull_indices(static_cast<int>(p.size()),
        [&](int i, int j) { return lex_less(p[i], p[j]); },
        [&](int i, int j, int k) { return cross(p[j] - p[i], p[k] - p[i]); }, keep_boundary);
}

inline std::pair<int, int> diameter_indices(const Polygon& hull) {
    return geometry_detail::diameter_indices(static_cast<int>(hull.size()),
        [&](int a, int b, int c, int d) { return cross(hull[b] - hull[a], hull[d] - hull[c]); },
        [&](int a, int b) { return distance_squared(hull[a], hull[b]); });
}

} // namespace detail

inline Polygon convex_hull(const Polygon& p, bool keep_boundary = false) {
    Polygon hull;
    for (int i : detail::hull_indices(p, keep_boundary)) hull.push_back(p[i]);
    return hull;
}

inline ld convex_diameter(const Polygon& hull) {
    if (hull.size() < 2) return 0;
    Polygon distinct;
    distinct.reserve(hull.size());
    for (Point p : hull) {
        if (distinct.empty() || distinct.back() != p) distinct.push_back(p);
    }
    if (distinct.size() > 1 && distinct.front() == distinct.back()) distinct.pop_back();
    if (distinct.size() <= 2) return distance(distinct.front(), distinct.back());
    Polygon vertices;
    vertices.reserve(distinct.size());
    for (std::size_t i = 0, n = distinct.size(); i < n; ++i) {
        if (!detail::flat_forward_turn(distinct[(i + n - 1) % n], distinct[i],
                                       distinct[(i + 1) % n])) {
            vertices.push_back(distinct[i]);
        }
    }
    if (vertices.size() < 2) {
        auto [a, b] = std::minmax_element(hull.begin(), hull.end(), detail::lex_less);
        return distance(*a, *b);
    }
    auto [a, b] = detail::diameter_indices(vertices);
    return distance(vertices[a], vertices[b]);
}

inline Polygon convex_cut(const Polygon& hull, const Line& l) {
    Polygon result;
    auto append = [&](Point p) {
        if (result.empty() || result.back() != p) result.push_back(p);
    };
    for (std::size_t i = 0, n = hull.size(); i < n; ++i) {
        Point a = hull[i], b = hull[(i + 1) % n];
        int sa = detail::side(l.a, l.b, a), sb = detail::side(l.a, l.b, b);
        if (sa >= 0) append(a);
        if ((n > 2 || i == 0) && sa * sb < 0) {
            append(detail::unique_line_intersection(l, Line(a, b)));
        }
    }
    if (result.size() > 1 && result.front() == result.back()) result.pop_back();
    return result;
}

inline Containment convex_contains(const Polygon& hull, Point p) {
    if (hull.size() <= 2) return contains(hull, p);
    Point origin = hull.front();
    int direction = cross(hull[1] - origin, hull.back() - origin) > 0 ? 1 : -1;
    auto side = [&](std::size_t i) { return direction * detail::side(origin, hull[i], p); };
    int first = side(1), last = side(hull.size() - 1);
    if (first < 0 || last > 0) return OUTSIDE;
    if (first == 0) return is_intersect(Segment(origin, hull[1]), p) ? BOUNDARY : OUTSIDE;
    if (last == 0) return is_intersect(Segment(origin, hull.back()), p) ? BOUNDARY : OUTSIDE;
    std::size_t left = 1, right = hull.size() - 1;
    while (right - left > 1) {
        std::size_t mid = left + (right - left) / 2;
        if (side(mid) >= 0) left = mid;
        else right = mid;
    }
    int turn = direction * detail::side(hull[left], hull[right], p);
    if (turn < 0) return OUTSIDE;
    return turn == 0 ? BOUNDARY : INSIDE;
}

enum class CircleRelation {
    CONTAINED, INTERNALLY_TANGENT, SECANT, EXTERNALLY_TANGENT, SEPARATE, COINCIDENT
};

inline Containment contains(const Circle& c, Point p) {
    int comparison = detail::compare_lengths(distance(c.p, p), c.r);
    if (comparison == 0) return BOUNDARY;
    return comparison < 0 ? INSIDE : OUTSIDE;
}

inline CircleRelation circle_relation(const Circle& a, const Circle& b) {
    using R = CircleRelation;
    ld d = distance(a.p, b.p);
    if (d == 0 && a.r == b.r) return R::COINCIDENT;
    if (d == 0) return R::CONTAINED;
    int inner = detail::compare_lengths(d, std::abs(a.r - b.r));
    if (inner < 0) return R::CONTAINED;
    if (inner == 0) return R::INTERNALLY_TANGENT;
    int outer = detail::compare_lengths(d, a.r + b.r);
    if (outer > 0) return R::SEPARATE;
    if (outer == 0) return R::EXTERNALLY_TANGENT;
    return R::SECANT;
}

inline std::vector<Point> cross_point(const Circle& c, const Line& l) {
    if (l.a == l.b) {
        if (contains(c, l.a) == BOUNDARY) return {l.a};
        return {};
    }
    ld d = distance(l, c.p);
    int comparison = detail::compare_lengths(d, c.r);
    if (comparison > 0) return {};
    Point unit = (l.b - l.a) / distance(l.a, l.b);
    Point foot = c.p - cross(unit, c.p - l.a) * detail::perpendicular(unit);
    if (comparison == 0) return {foot};
    ld half_chord = std::sqrt((c.r - d) * (c.r + d));
    return {foot - half_chord * unit, foot + half_chord * unit};
}

inline std::vector<Point> cross_point(const Circle& c, const Segment& s) {
    if (s.a == s.b) return cross_point(c, static_cast<const Line&>(s));
    ld length = distance(s.a, s.b);
    Point unit = (s.b - s.a) / length;
    // 短い半径を線分長基準の許容幅で覆わない。端点反転でも同じ幅を使う。
    ld tolerance = EPS * std::min({1.0L, length, c.r})
        + detail::roundoff * (length + c.r + std::max(distance(s.a, c.p), distance(s.b, c.p)));
    auto points = cross_point(c, static_cast<const Line&>(s));
    points.erase(std::remove_if(points.begin(), points.end(), [&](Point p) {
        ld along = dot(unit, p - s.a);
        return along < -tolerance || along > length + tolerance;
    }), points.end());
    return points;
}

inline std::vector<Point> cross_point(const Circle& a, const Circle& b) {
    using R = CircleRelation;
    auto relation = circle_relation(a, b);
    if (relation == R::CONTAINED || relation == R::SEPARATE) return {};
    if (relation == R::COINCIDENT) {
        if (a.r == 0) return {a.p};
        return {};
    }
    if (a.r == 0) return {a.p};
    if (b.r == 0) return {b.p};
    ld d = distance(a.p, b.p);
    Point unit = (b.p - a.p) / d;
    ld along = (d + (a.r - b.r) * ((a.r + b.r) / d)) / 2;
    Point foot = a.p + along * unit;
    if (relation != R::SECANT) return {foot};
    ld height = std::sqrt(std::max(0.0L, (a.r - along) * (a.r + along)));
    Point offset = height * detail::perpendicular(unit);
    return {foot - offset, foot + offset};
}

inline bool is_intersect(const Circle& c, const Line& l) {
    if (l.a == l.b) return contains(c, l.a) == BOUNDARY;
    return detail::compare_lengths(distance(l, c.p), c.r) <= 0;
}

inline bool is_intersect(const Circle& c, const Segment& s) {
    return !cross_point(c, s).empty();
}

inline bool is_intersect(const Circle& a, const Circle& b) {
    using R = CircleRelation;
    auto relation = circle_relation(a, b);
    return relation != R::CONTAINED && relation != R::SEPARATE;
}

inline std::vector<Point> cross_point(const Line& l, const Circle& c) { return cross_point(c, l); }
inline std::vector<Point> cross_point(const Segment& s, const Circle& c) { return cross_point(c, s); }
inline bool is_intersect(const Line& l, const Circle& c) { return is_intersect(c, l); }
inline bool is_intersect(const Segment& s, const Circle& c) { return is_intersect(c, s); }

inline std::vector<Point> tangent_points(const Circle& c, Point p) {
    auto position = contains(c, p);
    if (position == INSIDE) return {};
    if (c.r == 0) return {c.p};
    ld d = distance(c.p, p);
    Point unit = (p - c.p) / d;
    if (position == BOUNDARY) return {c.p + c.r * unit};
    ld along = c.r * (c.r / d);
    ld height = (c.r / d) * std::sqrt((d - c.r) * (d + c.r));
    Point foot = c.p + along * unit, offset = height * detail::perpendicular(unit);
    return {foot - offset, foot + offset};
}

inline std::vector<Line> common_tangents(const Circle& a, const Circle& b) {
    if (a.p == b.p) return {};
    if (a.r == 0 && b.r == 0) return {Line(a.p, b.p)};
    ld d = distance(a.p, b.p);
    Point axis = (b.p - a.p) / d;
    std::vector<Line> lines;
    for (int sign : {1, -1}) {
        ld delta = a.r - sign * b.r;
        int comparison = detail::compare_lengths(d, std::abs(delta));
        if (comparison >= 0) {
            ld along = std::clamp(delta / d, -1.0L, 1.0L);
            ld height = std::sqrt((1 - along) * (1 + along));
            if (comparison == 0) {
                along = std::copysign(1.0L, delta);
                height = 0;
            }
            for (int side : {-1, 1}) {
                Point normal = along * axis + (side * height) * detail::perpendicular(axis);
                Point contact = a.p + a.r * normal;
                Point end = b.p + (sign * b.r) * normal;
                if (comparison == 0 || contact == end) {
                    end = contact + detail::perpendicular(normal);
                }
                lines.emplace_back(contact, end);
                if (comparison == 0) break;
            }
        }
        if (a.r == 0 || b.r == 0) break;
    }
    return lines;
}

namespace detail {

inline Point circumcenter_unchecked(Point a, Point b, Point c) {
    Point u = b - a, v = c - a;
    Point relative = (std::norm(u) * perpendicular(v) - std::norm(v) * perpendicular(u))
        / (-2 * cross(u, v));
    return a + relative;
}

} // namespace detail

inline Point circumcenter(Point a, Point b, Point c) {
    if (detail::side(a, b, c) == 0) throw std::domain_error("the triangle is degenerate");
    return detail::circumcenter_unchecked(a, b, c);
}

inline Point gaisin(Point p, Point q, Point r) { return circumcenter(p, q, r); }

inline Circle circumcircle(Point a, Point b, Point c) {
    Point center = circumcenter(a, b, c);
    return Circle(center, distance(center, a));
}

inline Point incenter(Point a, Point b, Point c) {
    if (detail::side(a, b, c) == 0) throw std::domain_error("the triangle is degenerate");
    ld ab = distance(a, b), bc = distance(b, c), ca = distance(c, a);
    return a + (ca * (b - a) + ab * (c - a)) / (ab + bc + ca);
}

inline Circle incircle(Point a, Point b, Point c) {
    Point center = incenter(a, b, c);
    ld radius = std::abs(cross(b - a, c - a))
        / (distance(a, b) + distance(b, c) + distance(c, a));
    return Circle(center, radius);
}

inline ld intersection_area(const Circle& a, const Circle& b) {
    ld d = distance(a.p, b.p);
    if (d >= a.r + b.r) return 0;
    if (d <= std::abs(a.r - b.r)) {
        ld r = std::min(a.r, b.r);
        return PI * r * r;
    }
    ld along = (d + (a.r - b.r) * ((a.r + b.r) / d)) / 2;
    ld height = std::sqrt(std::max(0.0L, (a.r - along) * (a.r + along)));
    auto segment_area = [height](ld radius, ld offset) {
        ld angle = std::atan2(height, offset);
        return radius * radius * angle - offset * height;
    };
    return segment_area(a.r, along) + segment_area(b.r, d - along);
}

inline ld intersection_area(const Circle& c, const Polygon& polygon) {
    if (c.r == 0) return 0;
    ld sum = 0;
    for (std::size_t i = 0, n = polygon.size(); i < n; ++i) {
        Point a = polygon[i] - c.p, b = polygon[(i + 1) % n] - c.p;
        ld length = distance(a, b);
        if (length == 0) continue;
        Point unit = (b - a) / length;
        ld perpendicular_distance = std::abs(cross(unit, a));
        ld cuts[] = {0, length, length, length};
        if (perpendicular_distance < c.r) {
            ld middle = -dot(unit, a);
            ld half = std::sqrt((c.r - perpendicular_distance) * (c.r + perpendicular_distance));
            cuts[1] = std::clamp(middle - half, 0.0L, length);
            cuts[2] = std::clamp(middle + half, 0.0L, length);
        }
        for (int j = 0; j < 3; ++j) {
            if (cuts[j] == cuts[j + 1]) continue;
            Point u = cuts[j] == 0 ? a : a + cuts[j] * unit;
            Point v = cuts[j + 1] == length ? b : a + cuts[j + 1] * unit;
            if (std::abs((u + v) / 2.0L) < c.r) {
                sum += cross(u, v);
            } else {
                sum += c.r * c.r * std::atan2(cross(u, v), dot(u, v));
            }
        }
    }
    return std::abs(sum) / 2;
}

inline std::optional<std::pair<int, int>> closest_pair(const Polygon& points) {
    return geometry_detail::closest_indices(static_cast<int>(points.size()),
        [&](int i) { return points[i].real(); }, [&](int i) { return points[i].imag(); },
        [&](int i, int j) { return distance_squared(points[i], points[j]); });
}

inline std::optional<std::pair<int, int>> farthest_pair(const Polygon& points) {
    if (points.size() < 2) return std::nullopt;
    auto indices = detail::hull_indices(points, false);
    if (indices.size() == 1) return std::pair{0, 1};
    Polygon hull;
    hull.reserve(indices.size());
    for (int i : indices) hull.push_back(points[i]);
    auto [a, b] = detail::diameter_indices(hull);
    return std::pair{indices[a], indices[b]};
}

inline std::optional<Circle> minimum_enclosing_circle(const Polygon& points,
                                                      unsigned seed = std::random_device{}()) {
    auto diameter = [](Point a, Point b) {
        return Circle(a + (b - a) / 2.0L, distance(a, b) / 2);
    };
    auto circle = geometry_detail::enclosing_circle(points, seed,
        [](Point p) { return Circle(p, 0); }, diameter,
        [&](Point a, Point b, Point c) {
            if (detail::side(a, b, c) == 0) {
                return geometry_detail::collinear_circle(a, b, c, distance_squared, diameter);
            }
            Point center = detail::circumcenter_unchecked(a, b, c);
            return Circle(center, std::max({distance(center, a), distance(center, b), distance(center, c)}));
        },
        [](const Circle& c, Point p) {
            return detail::sign_of_difference(distance(c.p, p), c.r) > 0;
        });
    if (circle) {
        for (Point p : points) circle->r = std::max(circle->r, distance(circle->p, p));
    }
    return circle;
}

// Point は std::complex の別名なので、geom の外からも見える位置に演算子を置く。
// 同じ型のスカラーとの演算と、点同士の複素数演算は標準ライブラリに任せる。
namespace detail {

template <class T, class S>
using EnableMixedScalar = std::enable_if_t<std::is_same_v<T, ld>
    && std::is_arithmetic_v<S> && !std::is_same_v<S, ld>, int>;

} // namespace detail
} // namespace geom

template <class T, class S, geom::detail::EnableMixedScalar<T, S> = 0>
inline geom::Point operator/(const std::complex<T>& p, S k) {
    return p / static_cast<ld>(k);
}

template <class T, class S, geom::detail::EnableMixedScalar<T, S> = 0>
inline geom::Point operator*(const std::complex<T>& p, S k) {
    return p * static_cast<ld>(k);
}

template <class T, class S, geom::detail::EnableMixedScalar<T, S> = 0>
inline geom::Point operator*(S k, const std::complex<T>& p) {
    return static_cast<ld>(k) * p;
}

#endif // H_Point
