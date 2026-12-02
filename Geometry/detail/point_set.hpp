#ifndef MKREEM_GEOMETRY_DETAIL_POINT_SET_HPP
#define MKREEM_GEOMETRY_DETAIL_POINT_SET_HPP

#include <algorithm>
#include <numeric>
#include <optional>
#include <random>
#include <utility>
#include <vector>

namespace geometry_detail {

template <class Less, class Turn>
std::vector<int> hull_indices(int n, Less less, Turn turn, bool keep_boundary) {
    std::vector<int> order(n);
    std::iota(order.begin(), order.end(), 0);
    std::sort(order.begin(), order.end(), [&](int a, int b) {
        if (less(a, b)) return true;
        if (less(b, a)) return false;
        return a < b;
    });
    order.erase(std::unique(order.begin(), order.end(), [&](int a, int b) {
        return !less(a, b) && !less(b, a);
    }), order.end());
    if (order.size() <= 2) return order;
    if (keep_boundary && std::all_of(order.begin() + 1, order.end() - 1, [&](int i) {
        return turn(order.front(), order.back(), i) == 0;
    })) return order;

    std::vector<int> hull;
    hull.reserve(order.size());
    auto append = [&](int i, std::size_t start) {
        while (hull.size() >= start + 2) {
            auto det = turn(hull[hull.size() - 2], hull.back(), i);
            if (det > 0 || (keep_boundary && det == 0)) break;
            hull.pop_back();
        }
        hull.push_back(i);
    };
    for (int i : order) append(i, 0);
    hull.pop_back();
    std::size_t lower = hull.size();
    for (auto it = order.rbegin(); it != order.rend(); ++it) append(*it, lower);
    hull.pop_back();
    return hull;
}

template <class X, class Y, class Distance>
std::optional<std::pair<int, int>> closest_indices(int n, X x, Y y, Distance dist) {
    if (n < 2) return std::nullopt;
    std::vector<int> order(n), buffer(n), strip;
    strip.reserve(n);
    std::iota(order.begin(), order.end(), 0);
    auto by_y = [&](int a, int b) { return y(a) < y(b); };
    std::sort(order.begin(), order.end(), [&](int a, int b) {
        if (x(a) != x(b)) return x(a) < x(b);
        return by_y(a, b);
    });
    for (int i = 1; i < n; ++i) {
        int a = order[i - 1], b = order[i];
        if (x(a) == x(b) && y(a) == y(b)) return std::pair{a, b};
    }
    std::pair<int, int> best{order[0], order[1]};
    auto best_dist = dist(best.first, best.second);
    auto consider = [&](int a, int b) {
        auto d = dist(a, b);
        if (d < best_dist) {
            best_dist = d;
            best = {a, b};
        }
    };

    auto solve = [&](auto&& self, int left, int right) -> void {
        if (right - left <= 3) {
            for (int i = left; i < right; ++i) {
                for (int j = left; j < i; ++j) consider(order[j], order[i]);
            }
            std::sort(order.begin() + left, order.begin() + right, by_y);
            return;
        }
        int mid = left + (right - left) / 2;
        auto split_x = x(order[mid]);
        self(self, left, mid);
        self(self, mid, right);
        std::merge(order.begin() + left, order.begin() + mid, order.begin() + mid,
                   order.begin() + right, buffer.begin() + left, by_y);
        std::copy(buffer.begin() + left, buffer.begin() + right, order.begin() + left);
        strip.clear();
        for (int i = left; i < right; ++i) {
            int a = order[i];
            auto dx = x(a) - split_x;
            if (dx * dx >= best_dist) continue;
            for (auto it = strip.rbegin(); it != strip.rend(); ++it) {
                auto dy = y(a) - y(*it);
                if (dy * dy >= best_dist) break;
                consider(a, *it);
            }
            strip.push_back(a);
        }
    };
    solve(solve, 0, n);
    return best;
}

// Vertex order may be clockwise or counterclockwise. The hull must be strict.
template <class EdgeCross, class Distance>
std::pair<int, int> diameter_indices(int n, EdgeCross edge_cross, Distance dist) {
    if (n <= 2) return {0, n - 1};
    auto next = [n](int i) { return (i + 1) % n; };
    std::pair<int, int> best{0, 1};
    auto best_dist = dist(0, 1);
    auto consider = [&](int i, int j) {
        if (auto d = dist(i, j); d > best_dist) {
            best_dist = d;
            best = {i, j};
        }
    };
    int direction = edge_cross(0, 1, 1, 2) > 0 ? 1 : -1;
    int j = 1;
    for (int i = 0; i < n; ++i) {
        int end = next(i);
        auto change = [&] { return direction * edge_cross(i, end, j, next(j)); };
        while (change() > 0) j = next(j);
        consider(i, j);
        consider(end, j);
        if (change() == 0) {
            consider(i, next(j));
            consider(end, next(j));
        }
    }
    return best;
}

template <class Point, class Single, class Diameter, class ThroughThree, class Outside>
auto enclosing_circle(std::vector<Point> points, unsigned seed,
                      Single single, Diameter diameter, ThroughThree through_three, Outside outside)
    -> std::optional<decltype(single(points.front()))> {
    if (points.empty()) return std::nullopt;
    std::mt19937 rng(seed);
    std::shuffle(points.begin(), points.end(), rng);
    auto circle = single(points[0]);
    for (std::size_t i = 1; i < points.size(); ++i) {
        if (!outside(circle, points[i])) continue;
        circle = single(points[i]);
        for (std::size_t j = 0; j < i; ++j) {
            if (!outside(circle, points[j])) continue;
            circle = diameter(points[i], points[j]);
            for (std::size_t k = 0; k < j; ++k) {
                if (outside(circle, points[k])) {
                    circle = through_three(points[i], points[j], points[k]);
                }
            }
        }
    }
    return circle;
}

template <class Point, class Distance, class Diameter>
auto collinear_circle(Point a, Point b, Point c, Distance dist, Diameter diameter) {
    auto ab = dist(a, b), bc = dist(b, c), ca = dist(c, a);
    if (ab >= bc && ab >= ca) return diameter(a, b);
    if (bc >= ca) return diameter(b, c);
    return diameter(c, a);
}

} // namespace geometry_detail

#endif
