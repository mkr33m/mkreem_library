#ifndef MKREEM_GEOMETRY_DETAIL_CLOSEST_INTEGER_HPP
#define MKREEM_GEOMETRY_DETAIL_CLOSEST_INTEGER_HPP

#include <cmath>
#include <cstdint>
#include "point_set.hpp"

namespace geom_int::detail {

// For points in [-2^30, 2^30), even the squared diagonal fits in int64_t.
template <class Points>
inline std::optional<std::pair<int, int>> closest_grid(const Points& p, int n) {
    auto dist = [&](int i, int j) {
        auto x = p[i].x - p[j].x, y = p[i].y - p[j].y;
        return x * x + y * y;
    };
    if (n <= 24) {
        std::pair<int, int> best{0, 1};
        auto d = dist(0, 1);
        for (int i = 2; i < n && d; ++i) {
            for (int j = 0; j < i; ++j) {
                auto t = dist(j, i);
                if (t < d) {
                    d = t;
                    best = {j, i};
                }
            }
        }
        return best;
    }

    // A prefix gives an upper bound. A poor sample or excessive hash collisions
    // exhaust the linear comparison budget and trigger divide and conquer.
    auto best = closest_grid(p, std::max(16, n / 64));
    if (!best) return std::nullopt;
    auto d = dist(best->first, best->second);
    if (d == 0) return best;
    int shift = 0;
    std::uint64_t side = 1;
    while (side < (1ULL << 32) && side * side < std::uint64_t(d)) {
        side *= 2;
        ++shift;
    }
    // Largest integral coordinate difference that can improve the answer.
    // Correct the square root in integer arithmetic, including near 2^63.
    auto radius = [&]() {
        std::uint64_t r = std::sqrt(double(d));
        while (r * r >= std::uint64_t(d)) --r;
        while ((r + 1) * (r + 1) < std::uint64_t(d)) ++r;
        return r;
    };
    auto r = radius();
    std::uint64_t size = 1;
    while (size < 2ULL * n) size *= 2;
    std::vector<int> head(size, -1), next(n);
    std::int64_t budget = 32LL * n;
    constexpr std::uint32_t stride = 2654435769U;
    for (int i = 0; i < n; ++i) {
        const std::uint64_t x = p[i].x + (1LL << 30), y = p[i].y + (1LL << 30);
        // Modulo 2^32, moving one cell adds stride or 1 to the hash.
        // Collisions add candidates only. Every comparison uses the actual points.
        const auto h = std::uint32_t((x >> shift) * stride + (y >> shift));
        const auto u = x & (side - 1), v = y & (side - 1);
        const int left = u < r, down = v < r;
        const int right = u >= side - r, up = v >= side - r;
        for (int a = -left; a <= right; ++a) {
            for (int b = -down; b <= up; ++b) {
                const auto bucket = (h + a * stride + b) & (size - 1);
                for (int j = head[bucket]; j != -1; j = next[j]) {
                    if (--budget < 0) return std::nullopt;
                    auto t = dist(j, i);
                    if (t < d) {
                        best = std::pair{j, i};
                        if (t == 0) return best;
                        d = t;
                        r = radius();
                    }
                }
            }
        }
        next[i] = head[h & (size - 1)];
        head[h & (size - 1)] = i;
    }
    return best;
}

template <class Points>
inline std::optional<std::pair<int, int>> closest_integer(const Points& p) {
    const int n = int(p.size());
    if (n < 2) return std::nullopt;
    if (p[0] == p[1]) return std::pair{0, 1};
    constexpr std::uint64_t bias = 1ULL << 30;
    if (std::all_of(p.begin(), p.end(), [](auto q) {
        return ((q.x + bias) | (q.y + bias)) < 2 * bias;
    })) {
        if (auto best = closest_grid(p, n)) return best;
    }
    return geometry_detail::closest_indices(n,
        [&](int i) { return __int128_t(p[i].x); },
        [&](int i) { return __int128_t(p[i].y); },
        [&](int i, int j) { return distance_squared(p[i], p[j]); });
}

} // namespace geom_int::detail

#endif
