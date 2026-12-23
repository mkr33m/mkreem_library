#ifndef MKREEM_GEOMETRY_DETAIL_HULL_INTEGER_HPP
#define MKREEM_GEOMETRY_DETAIL_HULL_INTEGER_HPP

#include <algorithm>
#include <cstdint>
#include <vector>

namespace geom_int::detail {

// A coordinate span of at most 2^31 - 1 makes both determinants and
// squared distances fit in int64_t. Keep the original index for the diameter.
struct HullPoint {
    int x, y, index;

    bool operator<(const HullPoint& b) const {
        if (x != b.x) return x < b.x;
        if (y != b.y) return y < b.y;
        return index < b.index;
    }
};

inline std::int64_t hull_cross(HullPoint a, HullPoint b, HullPoint c) {
    return std::int64_t(b.x - a.x) * (c.y - a.y) - std::int64_t(b.y - a.y) * (c.x - a.x);
}

inline void sort_hull_points(std::vector<HullPoint>& v) {
    if (v.size() < 8192) {
        std::sort(v.begin(), v.end());
        return;
    }
    // Partition the observed x range. Comparison sorting within buckets keeps
    // the O(n log n) bound even for repeated x or badly skewed coordinates.
    int lo = v[0].x, hi = lo;
    for (auto a : v) {
        lo = std::min(lo, a.x);
        hi = std::max(hi, a.x);
    }
    std::vector<int> ends(v.size() / 4);
    const std::uint64_t scale = (std::uint64_t(ends.size()) << 32) / (std::uint64_t(hi - lo) + 1);
    auto bucket = [&](HullPoint a) { return ((a.x - lo) * scale) >> 32; };
    for (auto a : v) ++ends[bucket(a)];
    int pos = 0;
    for (auto& end : ends) {
        int count = end;
        end = pos;
        pos += count;
    }
    std::vector<HullPoint> sorted(v.size());
    for (auto a : v) sorted[ends[bucket(a)]++] = a;
    int begin = 0;
    for (int end : ends) {
        if (end - begin > 1) std::sort(sorted.begin() + begin, sorted.begin() + end);
        begin = end;
    }
    v.swap(sorted);
}

// Empty signals that a coordinate needs the wide path (or the input is empty).
template <class Points>
inline std::vector<HullPoint> strict_hull(const Points& p) {
    if (p.empty()) return {};
    const int n = int(p.size());
    std::vector<HullPoint> v;
    v.reserve(n);
    auto point = [&](int i) { return HullPoint{int(p[i].x), int(p[i].y), i}; };
    constexpr std::uint64_t bias = 1ULL << 30;
    auto fits = [](auto q) { return ((q.x + bias) | (q.y + bias)) < 2 * bias; };
    if (n <= 32) {
        for (int i = 0; i < n; ++i) {
            if (!fits(p[i])) return {};
            v.push_back(point(i));
        }
    } else {
        int sw = 0, se = 0, ne = 0, nw = 0;
        for (int i = 0; i < n; ++i) {
            auto [x, y] = p[i];
            if (!fits(p[i])) return {};
            if (x + y < p[sw].x + p[sw].y) sw = i;
            if (x - y > p[se].x - p[se].y) se = i;
            if (x + y > p[ne].x + p[ne].y) ne = i;
            if (x - y < p[nw].x - p[nw].y) nw = i;
        }
        HullPoint a = point(sw), b = point(se), c = point(ne), d = point(nw);
        // The four support points form a (possibly flat) inscribed quadrilateral.
        // Retain its corners and all points strictly outside at least one edge.
        for (int i = 0; i < n; ++i) {
            HullPoint q = point(i);
            if (hull_cross(a, b, q) < 0 || hull_cross(b, c, q) < 0 ||
                hull_cross(c, d, q) < 0 || hull_cross(d, a, q) < 0 ||
                i == sw || i == se || i == ne || i == nw) v.push_back(q);
        }
    }
    sort_hull_points(v);
    v.erase(std::unique(v.begin(), v.end(), [](HullPoint u, HullPoint w) {
        return u.x == w.x && u.y == w.y;
    }), v.end());
    if (v.size() <= 2) return v;

    std::vector<HullPoint> hull;
    hull.reserve(v.size() + 1);
    auto append = [&](HullPoint q, std::size_t start) {
        while (hull.size() >= start + 2 && hull_cross(hull[hull.size() - 2], hull.back(), q) <= 0) {
            hull.pop_back();
        }
        hull.push_back(q);
    };
    for (auto q : v) append(q, 0);
    std::size_t right = hull.size() - 1;
    for (std::size_t i = v.size() - 1; i-- > 0;) append(v[i], right);
    hull.pop_back();
    return hull;
}

// Merge the edge directions of the lower chain and the negated upper chain.
// The two walks from the lexicographic extremes enumerate antipodal pairs.
inline std::pair<int, int> hull_diameter(const std::vector<HullPoint>& h) {
    if (h.size() == 1) return {0, 1};
    const int n = int(h.size());
    int right = 1;
    while (right + 1 < n && h[right] < h[right + 1]) ++right;
    int i = 0, j = right;
    std::int64_t best = -1;
    std::pair<int, int> answer;
    while (i < right || j < n) {
        HullPoint a = h[i], b = h[j == n ? 0 : j];
        std::int64_t x = a.x - b.x, y = a.y - b.y;
        auto dist = x * x + y * y;
        if (dist > best) {
            best = dist;
            answer = {a.index, b.index};
        }
        if (j == n) {
            ++i;
        } else if (i == right) {
            ++j;
        } else {
            HullPoint c = h[i + 1], d = h[j + 1 == n ? 0 : j + 1];
            auto det = std::int64_t(c.x - a.x) * (d.y - b.y)
                     - std::int64_t(c.y - a.y) * (d.x - b.x);
            if (det <= 0) ++i;
            else ++j;
        }
    }
    return answer;
}

} // namespace geom_int::detail

#endif
