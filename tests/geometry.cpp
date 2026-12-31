#include "../Geometry/geometry.hpp"
#include "../Geometry/geometry_integer.hpp"

#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <limits>
#include <random>
#include <stdexcept>
#include <vector>

int check_geometry_other_translation_unit();

namespace {

using namespace geom;
namespace gi = geom_int;
using R = CircleRelation;

void check_boundary_cases() {
    Point o(0, 0), x(1, 0), y(0, 1);
    Line axis(o, x), vertical(x, x + y), upper(y, x + y), point(x, x);
    assert(ccw(o, x, y) == COUNTER_CLOCKWISE && ccw(o, x, -y) == CLOCKWISE);
    assert(ccw(o, x, -x) == ONLINE_BACK && ccw(o, x, 2.0L * x) == ONLINE_FRONT);
    assert(ccw(o, x, x / 2.0L) == 3 && ccw(o, o, o) == 3 && ccw(o, o, x) == ONLINE_FRONT);
    assert(ccw(o, x, Point(0.5L, EPS / 2)) == 3);
    assert(is_collinear({}) && is_collinear({o}) && is_collinear({o, x}));
    assert(is_collinear(o, o, y) && is_collinear(o, x, -x));
    assert(is_collinear({o, o, o, o}) && is_collinear(o, o, y, -y, y));
    assert(!is_collinear({o, o, x, x, y}) && !is_collinear(o, o, x, y));
    assert(!is_collinear(o, x, Point(0.5L, EPS / 2)));
    assert(!is_collinear(1, 2, 3, 4)); // macros.hpp の整数 4 引数版
    const Point near(1, std::nextafter(1.0L, 2.0L)), far(2, 2);
    assert(is_collinear(o, near, far) && is_collinear(near, far, o));
    assert(!is_collinear(Polygon{o, near, far, x}));

    assert(projection(Segment(o, x), Point(2, 3)) == Point(2, 0));
    assert(projection(point, y) == x && reflection(point, y) == Point(2, -1));
    assert(refrection(axis, Point(2, 3)) == reflection(axis, Point(2, 3)));
    assert(is_orthogonal(axis, vertical) && !is_orthogonal(axis, point));
    assert(is_parallel(axis, upper) && !is_parallel(axis, point));
    assert(std::get<Line>(intersection(axis, Line(x, o))).a == x);
    assert(std::get<Point>(intersection(axis, vertical)) == x);
    assert(std::holds_alternative<std::monostate>(intersection(axis, upper)));
    try {
        (void)cross_point(axis, upper);
        assert(false);
    } catch (const std::domain_error&) {
    }
    Segment a(o, 2.0L * x), b(3.0L * x, x), c(y, x + y);
    auto overlap = std::get<Segment>(intersection(a, b));
    assert(overlap.a == x && overlap.b == 2.0L * x);
    assert(cross_point(a, b) == x && cross_point(a, Segment(x, o)) == x);
    assert(std::get<Point>(intersection(a, Segment(2.0L * x, 3.0L * x))) == 2.0L * x);
    assert(std::get<Point>(intersection(a, Segment(x, x))) == x);
    assert(std::holds_alternative<Segment>(intersection(axis, a)));
    assert(std::get<Point>(intersection(a, vertical)) == x);
    assert(!is_intersect(a, c) && !is_intersect(axis, c));
    assert(!is_intersect(Segment(x, x), y));
    assert(distance(a, c) == 1 && distance(a, point) == 0 && distance(axis, upper) == 1);
    assert(distance(upper, a) == 1 && distance(a, Point(3, 0)) == 1);
    assert(distance_squared(x, y) == 2);
    assert(cross_point(Segment(o, x), Segment(Point(2, 1), Point(2, 2))) == Point(2, 0));

    Circle unit(o, 1), zero(x, 0), other_zero(y, 0);
    assert(Circle().r == 0 && Circle(o, -EPS).r == 0);
    assert(contains(unit, o) == INSIDE && contains(unit, x) == BOUNDARY);
    assert(contains(unit, Point(1 + EPS / 2, 0)) == BOUNDARY);
    assert(contains(unit, Point(1 + 2 * EPS, 0)) == OUTSIDE);
    assert(contains(Circle(o, 1e-12L), o) == INSIDE);
    assert(circle_relation(unit, unit) == R::COINCIDENT && is_intersect(unit, unit));
    assert(cross_point(unit, unit).empty() && common_tangents(unit, unit).empty());
    assert(circle_relation(unit, Circle(o, 2)) == R::CONTAINED);
    assert(circle_relation(unit, zero) == R::INTERNALLY_TANGENT);
    assert(circle_relation(unit, Circle(x, 1)) == R::SECANT);
    assert(circle_relation(unit, Circle(2.0L * x, 1)) == R::EXTERNALLY_TANGENT);
    assert(circle_relation(unit, Circle(3.0L * x, 1)) == R::SEPARATE);
    assert(cross_point(unit, zero) == Polygon{x});
    assert(cross_point(zero, zero) == Polygon{x});
    assert(cross_point(unit, Segment(o, x)) == Polygon{x});
    assert(cross_point(unit, Segment(x, x)) == Polygon{x});
    assert(!is_intersect(unit, Segment(-x / 2.0L, x / 2.0L)));
    assert(cross_point(unit, axis).size() == 2 && cross_point(unit, vertical) == Polygon{x});
    assert(tangent_points(unit, o).empty());
    assert(tangent_points(unit, x) == Polygon{x});
    assert(tangent_points(zero, y) == Polygon{x});
    assert(common_tangents(zero, other_zero).size() == 1);
    assert(common_tangents(unit, zero).size() == 1);
    for (int offset = 1; offset <= 3; ++offset) {
        Circle c(offset * 1.0L * x, 1);
        auto tangents = common_tangents(unit, c);
        assert(tangents.size() == static_cast<std::size_t>(offset + 1));
        for (Line l : tangents) {
            assert(l.a != l.b && contains(unit, l.a) == BOUNDARY);
            assert(equal(distance(l, c.p), c.r));
        }
    }
    Circle circum = circumcircle(o, Point(4, 0), Point(0, 3));
    assert(circum.p == Point(2, 1.5) && circum.r == 2.5L);
    assert(gaisin(o, Point(4, 0), Point(0, 3)) == circum.p);
    Circle in = incircle(o, Point(4, 0), Point(0, 3));
    assert(in.p == Point(1, 1) && in.r == 1);
    try {
        (void)incircle(o, x, 2.0L * x);
        assert(false);
    } catch (const std::domain_error&) {
    }

    Polygon empty, singleton{o}, segment{o, x};
    assert(!closest_pair(empty) && !farthest_pair(singleton) && !minimum_enclosing_circle(empty, 0));
    assert(minimum_enclosing_circle(singleton, 0)->r == 0);
    assert(contains(empty, o) == OUTSIDE && contains(singleton, o) == BOUNDARY);
    assert(convex_contains(segment, x / 2.0L) == BOUNDARY && perimeter(segment) == 2);
    assert(convex_cut(segment, Line(Point(1, 0), Point(1, 1))) == segment);
    auto cut = convex_cut(segment, Line(Point(0.5L, 0), Point(0.5L, 1)));
    assert((cut == Polygon{o, Point(0.5L, 0)}));
    Polygon square{Point(-2, -2), Point(2, -2), Point(2, 2), Point(-2, 2)};
    assert(area(square) == 16 && perimeter(square) == 16);
    assert(equal(intersection_area(unit, square), PI));
    assert(equal(intersection_area(unit, unit), PI));
    assert(equal(intersection_area(unit, convex_cut(square, vertical)), PI));
    assert(intersection_area(unit, Circle(2.0L * x, 1)) == 0);
    assert(intersection_area(unit, Circle(o, 1.0L / 2)) == PI / 4);
    assert(is_convex(square) && signed_area(square) == 16);
    std::reverse(square.begin(), square.end());
    assert(is_convex(square) && signed_area(square) == -16 && convex_contains(square, o) == INSIDE);
    assert(equal(convex_diameter({o, x, Point(2, 0), Point(2, 1), y, y, o}), std::sqrt(5.0L)));
    assert(convex_diameter({o, x, Point(2, 0), Point(3, 0)}) == 3);
    Polygon decimal_diamond;
    for (int side = 0; side < 4; ++side) {
        for (int k = 0; k < 100; ++k) {
            ld offset = k / 10.0L;
            Point p(offset, (k - 100) / 10.0L);
            for (int i = 0; i < side; ++i) p *= Point(0, 1);
            decimal_diamond.push_back(p);
        }
    }
    assert(is_convex(decimal_diamond));
    assert(equal(convex_diameter(decimal_diamond), 20));
    assert(!is_convex({Point(1, 1), Point(2, 2), Point(0, 2), o, Point(2, 0), Point(1, 1)}));

    constexpr std::int64_t bnd = std::int64_t{1} << 61;
    const gi::Point lo{-bnd, -bnd}, hi{bnd, bnd}, up{-bnd, bnd}, down{bnd, -bnd};
    const gi::Wide extent = gi::Wide(2) * bnd;
    assert(gi::distance_squared(lo, hi) == 2 * extent * extent);
    assert(gi::cross(lo, down, up) == extent * extent);
    assert(gi::is_collinear({}) && gi::is_collinear({lo}) && gi::is_collinear({lo, hi}));
    assert(gi::is_collinear(lo, lo, up) && gi::is_collinear(lo, hi, gi::Point{}));
    assert(gi::is_collinear({lo, lo, lo}) && gi::is_collinear(lo, lo, hi, gi::Point{}, lo));
    assert(!gi::is_collinear({lo, lo, hi, up}) && !gi::is_collinear(lo, lo, hi, up));
    assert(!gi::is_collinear(lo, down, up));
    assert(gi::area_twice({lo, down, hi, up}) == 2 * extent * extent);
    assert(gi::is_intersect(gi::Segment{lo, hi}, gi::Segment{up, down}));
    assert(gi::ccw(lo, hi, gi::Point{}) == 3 && gi::contains({lo, down, hi, up}, {}) == gi::INSIDE);
    constexpr std::int64_t r = std::int64_t{1} << 29;
    gi::CircleSupport support{{gi::Point{r, 0}, gi::Point{0, r}, gi::Point{-r, 0}}, 3};
    assert(gi::contains(support, {0, -r}) == gi::BOUNDARY);
    assert(gi::contains(support, {1, -r}) == gi::OUTSIDE);
    assert(gi::contains(support, {0, 1 - r}) == gi::INSIDE);
}

gi::Wide exact_distance(gi::Point a, gi::Point b) {
    gi::Wide x = gi::Wide(a.x) - b.x, y = gi::Wide(a.y) - b.y;
    return x * x + y * y;
}

void check_integer_pairs(const gi::Polygon& p, gi::Wide nearest, gi::Wide farthest) {
    auto check = [&](auto pair, gi::Wide expected) {
        assert(pair && pair->first != pair->second);
        assert(exact_distance(p.at(pair->first), p.at(pair->second)) == expected);
    };
    check(gi::closest_pair(p), nearest);
    check(gi::farthest_pair(p), farthest);
}

void check_large_integer_sets() {
    using I = std::int64_t;
    constexpr I b = I{1} << 61, r = I{1} << 29;
    constexpr gi::Wide square = gi::Wide(b) * b;
    assert(!gi::closest_pair({}) && !gi::farthest_pair({{b, b}}));
    assert(!gi::minimum_enclosing_circle({}, 0));
    // The competing squared distances differ by only one, even beyond 64 bits.
    check_integer_pairs({{0, 0}, {b, 1}, {-b, 0}}, square, 4 * square + 1);
    check_integer_pairs({{-b, 0}, {b, 0}, {b, 1}}, 1, 4 * square + 1);

    std::mt19937_64 rng(18051);
    for (I limit : {I{1000000000}, (I{1} << 30) - 1, I{1} << 30, I{1} << 31, b}) {
        std::uniform_int_distribution<I> coord(-limit, limit);
        gi::Polygon p{{-limit, -limit}, {limit, limit}};
        for (int i = 0; i < 1023; ++i) p.push_back({coord(rng), coord(rng)});
        std::shuffle(p.begin(), p.end(), rng);
        gi::Wide lo = exact_distance(p[0], p[1]), hi = lo;
        for (std::size_t i = 0; i < p.size(); ++i) {
            for (std::size_t j = 0; j < i; ++j) {
                gi::Wide d = exact_distance(p[i], p[j]);
                lo = std::min(lo, d);
                hi = std::max(hi, d);
            }
        }
        check_integer_pairs(p, lo, hi);
    }

    // A dense grid has many tied nearest pairs and four long collinear sides.
    constexpr I m = 1000000000, step = m / 64;
    gi::Polygon grid, boundary, corners{{-m, -m}, {m, -m}, {m, m}, {-m, m}};
    for (I x = -m; x <= m; x += step) {
        for (I y = -m; y <= m; y += step) grid.push_back({x, y});
    }
    for (I i = -m; i < m; i += step) boundary.push_back({i, -m});
    for (I i = -m; i < m; i += step) boundary.push_back({m, i});
    for (I i = -m; i < m; i += step) boundary.push_back({-i, m});
    for (I i = -m; i < m; i += step) boundary.push_back({-m, -i});
    std::shuffle(grid.begin(), grid.end(), rng);
    check_integer_pairs(grid, step * step, 8 * m * m);
    grid.push_back(corners[0]);
    check_integer_pairs(grid, 0, 8 * m * m);
    assert(gi::convex_hull(grid) == corners && gi::convex_hull(grid, true) == boundary);

    // All parabola samples are vertices. The apex and the bottom form the diameter.
    gi::Polygon curve;
    for (I i = -8192; i <= 8192; ++i) curve.push_back({i, i * i - b});
    curve.push_back({0, b});
    auto shuffled = curve;
    std::shuffle(shuffled.begin(), shuffled.end(), rng);
    assert(gi::convex_hull(shuffled) == curve);
    check_integer_pairs(shuffled, 2, 4 * square);

    // Exercise the narrow bucket sort with very small x span and many vertices.
    curve.pop_back();
    for (auto& a : curve) a.y += b;
    shuffled = curve;
    std::shuffle(shuffled.begin(), shuffled.end(), rng);
    assert(gi::convex_hull(shuffled) == curve);
    check_integer_pairs(shuffled, 2, gi::Wide(8192) * 8192 * (1 + 8192LL * 8192));

    gi::Polygon line;
    for (I i = -r; i <= r; i += r / 8192) line.push_back({-r, i});
    shuffled = line;
    std::shuffle(shuffled.begin(), shuffled.end(), rng);
    assert((gi::convex_hull(shuffled) == gi::Polygon{line.front(), line.back()}));
    assert(gi::convex_hull(shuffled, true) == line);
    check_integer_pairs(shuffled, (r / 8192) * (r / 8192), 4 * r * r);
    auto diameter = gi::minimum_enclosing_circle(shuffled, 7).value();
    assert(diameter.size == 2 && gi::contains(diameter, {0, 0}) == gi::BOUNDARY);
    assert(gi::contains(diameter, {0, 1}) == gi::OUTSIDE);
    gi::Polygon same(16385, {-r, -r});
    check_integer_pairs(same, 0, 0);
    assert(gi::convex_hull(same, true) == gi::Polygon{same.front()});
    assert(gi::minimum_enclosing_circle(same, 9).value().size == 1);

    // Only the three vertices of this acute triangle lie on the circle (2, 0), radius 5k.
    constexpr I k = (r - 2) / 5;
    gi::Polygon triangle{{r, 0}, {2 - 3 * k, 4 * k}, {2 - 3 * k, -4 * k}};
    for (I i = 1; i <= 8192; ++i) triangle.push_back({i + 2, 5 * k - 1});
    for (unsigned seed : {0u, 1u, 42u}) {
        auto circle = gi::minimum_enclosing_circle(triangle, seed).value();
        assert(circle.size == 3);
        for (std::size_t i = 0; i < triangle.size(); ++i) {
            assert(gi::contains(circle, triangle[i]) == (i < 3 ? gi::BOUNDARY : gi::INSIDE));
        }
        assert(gi::contains(circle, {2, -5 * k}) == gi::BOUNDARY);
        assert(gi::contains(circle, {3, -5 * k}) == gi::OUTSIDE);
    }
}

bool brute_intersects(gi::Point a, gi::Point b, gi::Point c, gi::Point d) {
    // Project both segments onto each edge normal, and check the coordinate intervals too.
    gi::Point axes[]{{1, 0}, {0, 1}, {a.y - b.y, b.x - a.x}, {c.y - d.y, d.x - c.x}};
    for (gi::Point axis : axes) {
        auto project = [&](gi::Point p) { return axis.x * p.x + axis.y * p.y; };
        auto [lo, hi] = std::minmax({project(a), project(b)});
        auto [bottom, top] = std::minmax({project(c), project(d)});
        if (hi < bottom || top < lo) return false;
    }
    return true;
}

Circle brute_circle(const Polygon& p) {
    Circle best(Point(), 0);
    best.r = std::numeric_limits<ld>::infinity();
    auto consider = [&](Point c, ld r) {
        if (r >= best.r) return;
        for (Point v : p) {
            if (std::abs(v - c) > r + 1e-10L) return;
        }
        best = Circle(c, r);
    };
    for (Point a : p) {
        consider(a, 0);
        for (Point b : p) {
            consider((a + b) / 2.0L, std::abs(a - b) / 2);
            for (Point c : p) {
                ld det = 2 * (a.real() * (b.imag() - c.imag())
                    + b.real() * (c.imag() - a.imag()) + c.real() * (a.imag() - b.imag()));
                if (det == 0) continue;
                ld x = std::norm(a) * (b.imag() - c.imag()) + std::norm(b) * (c.imag() - a.imag())
                    + std::norm(c) * (a.imag() - b.imag());
                ld y = std::norm(a) * (c.real() - b.real()) + std::norm(b) * (a.real() - c.real())
                    + std::norm(c) * (b.real() - a.real());
                Point center(x / det, y / det);
                consider(center, std::abs(center - a));
            }
        }
    }
    return best;
}

void check_random_cases() {
    std::mt19937 rng(23876);
    std::uniform_int_distribution<int> coord(-8, 8), size(1, 18);
    auto generate = [&] { return gi::Point{coord(rng), coord(rng)}; };
    auto real = [](gi::Point p) { return Point(p.x, p.y); };
    for (int trial = 0; trial < 2000; ++trial) {
        gi::Polygon q(size(rng));
        Polygon p;
        for (auto& v : q) {
            v = generate();
            p.push_back(real(v));
        }
        Polygon hull = convex_hull(p), weak_hull = convex_hull(p, true);
        auto integer_hull = gi::convex_hull(q);
        assert(hull.size() == integer_hull.size());
        bool collinear = true;
        for (auto a : q) for (auto b : q) for (auto c : q) {
            if (a.x * (b.y - c.y) + b.x * (c.y - a.y) + c.x * (a.y - b.y) != 0)
                collinear = false;
        }
        assert(is_collinear(p) == collinear && gi::is_collinear(q) == collinear);
        for (std::size_t i = 0; i < hull.size(); ++i) assert(hull[i] == real(integer_hull[i]));
        assert(is_convex(hull));
        for (std::size_t i = 0; i < hull.size(); ++i) {
            Point a = hull[i], b = hull[(i + 1) % hull.size()];
            for (Point v : p) assert(cross(b - a, v - a) >= 0);
        }
        for (Point v : p) assert(contains(hull, v) != OUTSIDE);
        for (int query = 0; query < 8; ++query) {
            auto a = generate(), b = generate(), c = generate(), d = generate();
            bool expected = brute_intersects(a, b, c, d);
            Segment s(real(a), real(b)), t(real(c), real(d));
            assert(is_intersect(s, t) == expected && gi::is_intersect({a, b}, {c, d}) == expected);
            assert((distance(s, t) == 0) == expected);
            assert(convex_contains(hull, real(a)) == contains(hull, real(a)));
            assert(static_cast<int>(contains(hull, real(a))) == gi::contains(integer_hull, a));
        }
        if (p.size() >= 2) {
            ld nearest = distance_squared(p[0], p[1]), farthest = nearest;
            for (std::size_t i = 0; i < p.size(); ++i) {
                for (std::size_t j = 0; j < i; ++j) {
                    auto d = distance_squared(p[i], p[j]);
                    nearest = std::min(nearest, d);
                    farthest = std::max(farthest, d);
                }
            }
            auto check_pair = [&](auto result, ld expected) {
                assert(result && result->first != result->second);
                assert(distance_squared(p[result->first], p[result->second]) == expected);
            };
            check_pair(closest_pair(p), nearest);
            check_pair(farthest_pair(p), farthest);
            check_pair(gi::closest_pair(q), nearest);
            check_pair(gi::farthest_pair(q), farthest);
            assert(equal(convex_diameter(weak_hull), std::sqrt(farthest)));
            std::reverse(weak_hull.begin(), weak_hull.end());
            assert(equal(convex_diameter(weak_hull), std::sqrt(farthest)));
        }
        Point a = real(generate()), b = real(generate());
        auto left = convex_cut(hull, Line(a, b)), right = convex_cut(hull, Line(b, a));
        if (a != b) assert(equal(area(left) + area(right), area(hull)));
        Circle brute = brute_circle(p);
        auto circle = minimum_enclosing_circle(p, trial).value();
        auto exact = gi::minimum_enclosing_circle(q, trial).value();
        const gi::CirclePredicate classify(exact);
        assert(equal(circle.r, brute.r) && std::abs(circle.p - brute.p) < EPS);
        for (std::size_t i = 0; i < p.size(); ++i) {
            auto expected = std::abs(std::abs(p[i] - brute.p) - brute.r) < 1e-10L
                ? gi::BOUNDARY : gi::INSIDE;
            assert(gi::contains(exact, q[i]) == expected);
            assert(classify(q[i]) == expected);
            assert(contains(circle, p[i]) != OUTSIDE);
        }
    }
}

void check_circle_predicate() {
    constexpr std::int64_t b = 1 << 29;
    gi::Point a{b, 0}, opposite{-b, 0}, top{0, b};
    const gi::CirclePredicate singleton(gi::CircleSupport{{a, top, opposite}, 1});
    assert(singleton(a) == gi::BOUNDARY && singleton(top) == gi::OUTSIDE);
    for (auto support : {gi::CircleSupport{{a, opposite, {}}, 2},
                         gi::CircleSupport{{a, top, opposite}, 3},
                         gi::CircleSupport{{a, opposite, top}, 3}}) {
        const gi::CirclePredicate classify(support);
        assert(classify({0, -b}) == gi::BOUNDARY);
        assert(classify({b - 1, 0}) == gi::INSIDE);
        assert(classify({b, 1}) == gi::OUTSIDE);
    }
}

} // namespace

int main() {
    assert(check_geometry_other_translation_unit() == 3);
    check_boundary_cases();
    check_large_integer_sets();
    check_random_cases();
    check_circle_predicate();
    std::cout << "Geometry boundary and multi-TU checks, 2000 random point sets and 16000 segment pairs passed.\n";
}
