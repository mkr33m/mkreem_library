// g++ -std=c++17 -O2 -I. tests/perf_geometry_integer.cpp -o mec
// For both benchmark builds add -DMEC_BENCH and select the header with -I.
// --check prints boundary digests without timing, --bench times one batch.
#include "Geometry/geometry_integer.hpp"

#include <chrono>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <string>

namespace {
using namespace geom_int;
using I = std::int64_t;
constexpr I limit = I{1} << 29;
constexpr unsigned seed = 424242;

void check(bool ok) {
    if (!ok) std::abort();
}

I floor_sqrt(I s) {
    I y = static_cast<I>(std::sqrt(s));
    while (y * y > s) --y;
    while ((y + 1) * (y + 1) <= s) ++y;
    return y;
}

// Successive farthest points force eight updates before the full-set fallback.
Polygon fallback_case(int n) {
    constexpr I r = 500000000;
    Polygon p{{0, r}, {0, -r}, {-350000000, 0}, {350000000, 350000000}};
    for (int i = 0; i < 8; ++i) {
        I x = (r / 2) >> i, t = 600000 - (300000 >> i);
        p.push_back({x, floor_sqrt(r * r - x * x + 2 * t * x)});
    }
    p.resize(n);
    return p;
}

#ifndef MEC_BENCH
// A covering diameter or a covering circumcircle of an acute triangle is
// minimal for its own support. Test coverage with the independent determinant.
CircleSupport brute(Polygon p) {
    std::sort(p.begin(), p.end());
    p.erase(std::unique(p.begin(), p.end()), p.end());
    if (p.size() == 1) return {{p[0], {}, {}}, 1};
    auto covers = [&](const CircleSupport& c) {
        for (auto a : p) if (contains(c, a) == OUTSIDE) return false;
        return true;
    };
    for (std::size_t i = 0; i < p.size(); ++i) {
        for (std::size_t j = 0; j < i; ++j) {
            CircleSupport diameter{{p[i], p[j], {}}, 2};
            if (covers(diameter)) return diameter;
            for (std::size_t k = 0; k < j; ++k) {
                Wide a = distance_squared(p[i], p[j]), b = distance_squared(p[j], p[k]);
                Wide c = distance_squared(p[k], p[i]);
                if (2 * std::max({a, b, c}) >= a + b + c) continue;
                CircleSupport triangle{{p[i], p[j], p[k]}, 3};
                if (covers(triangle)) return triangle;
            }
        }
    }
    std::abort();
}

void compare(const Polygon& p, unsigned s) {
    const auto expected = brute(p);
    const auto actual = minimum_enclosing_circle(p, s).value();
    const CirclePredicate classify(actual);
    for (int i = 0; i < actual.size; ++i) check(contains(expected, actual.points[i]) == BOUNDARY);
    for (auto a : p) {
        auto side = contains(expected, a);
        check(contains(actual, a) == side && classify(a) == side);
    }
}

// Compare the exact index, including first occurrences of tied maxima.
void scan(const Polygon& p, CircleSupport c) {
    auto [l, r] = std::minmax_element(p.begin(), p.end(), [](Point a, Point b) { return a.x < b.x; });
    auto [b, t] = std::minmax_element(p.begin(), p.end(), [](Point a, Point b) { return a.y < b.y; });
    auto result = detail::farthest_outside_wide(p, c, r->x - l->x, t->y - b->y);
    check(result == detail::farthest_outside<Wide>(p, c));
}

void regression() {
    check(!minimum_enclosing_circle({}, 0));
    compare(Polygon(64, {-limit, limit}), 1);
    Polygon corners{{-limit, -limit}, {limit, limit}, {-limit, limit}, {limit, -limit}};
    corners.resize(65);
    compare(corners, seed);
    Polygon line{{-limit, limit}, {limit, -limit}};
    for (I i = -32; i <= 32; ++i) line.push_back({i, -i});
    compare(line, 1);
    // Determinant of magnitude 1, with a quotient too large even for int64_t.
    Polygon flat{{-limit, 0}, {limit - 1, 2}, {0, 1}, {0, limit}, {0, -limit}};
    scan(flat, {{flat[0], flat[1], flat[2]}, 3});
    scan(flat, {{flat[0], flat[2], flat[1]}, 3});
    constexpr I r = 500000000;
    Polygon ring{{r, 0}, {-r, 0}, {0, r}, {0, -r}, {3 * r / 5, 4 * r / 5}, {-3 * r / 5, -4 * r / 5}};
    while (ring.size() < 64) ring.push_back(ring[ring.size() % 6]);
    compare(ring, 0);
    scan(ring, {{ring[0], ring[2], ring[3]}, 3});
    scan(ring, {{ring[2], ring[3], {}}, 2});
    check(detail::farthest_outside_wide(ring, {{ring[0], {}, {}}, 1}, 2 * r, 2 * r) == &ring[1]);
    // Twice the center is (1/r, 0). A zero estimate hides positive power 3/5.
    Polygon close{{0, r}, {0, -r}, {r, 1}, {-355000000, 350000000}, {-3 * r / 5, 4 * r / 5}};
    close.resize(64);
    // With doubled center (4/5, 0), even a negative estimate (-199999998)
    // can hide an outside point. Rotate to exercise both signs and axes.
    Polygon negative = close;
    negative[2].y = 20000;
    negative[4] = {-3 * r / 5 - 1, 4 * r / 5 - 1};
    for (auto p : {close, negative}) {
        for (unsigned s : {0u, 1u, 42u, seed}) {
            scan(p, {{p[0], p[1], p[2]}, 3});
            compare(p, s);
            for (auto& a : p) a = {-a.y, a.x};
        }
    }
    for (unsigned s : {0u, 1u, 42u, seed}) compare(fallback_case(64), s);

    std::mt19937_64 rng(seed);
    for (int n : {63, 64, 65}) {
        for (I w : {I{27999}, I{28000}, I{28001}, 2 * limit}) {
            for (int trial = 0; trial < 24; ++trial) {
                const I h = trial % 2 ? w / 2 : w;
                Polygon p{{0, h / 3}, {w, h / 2}, {w / 2, 0}, {w / 3, h}};
                while (int(p.size()) < n) p.push_back({I(rng() % (w + 1)), I(rng() % (h + 1))});
                for (auto& a : p) {
                    a.x -= limit;
                    a.y += limit - h;
                    if (trial & 2) std::swap(a.x, a.y);
                }
                std::shuffle(p.begin(), p.end(), rng);
                compare(p, rng());
            }
        }
    }
    for (int trial = 0; trial < 2000; ++trial) {
        I m = trial % 2 ? limit : 14000;
        std::uniform_int_distribution<I> coord(-m, m);
        Polygon p(1 + rng() % 14);
        for (auto& a : p) a = {coord(rng), coord(rng)};
        while (p.size() < 64) p.push_back(p[rng() % p.size()]);
        std::shuffle(p.begin(), p.end(), rng);
        compare(p, rng());
        scan(p, {{p[0], p[1], {}}, 2});
        if (orientation(p[0], p[1], p[2])) scan(p, {{p[0], p[1], p[2]}, 3});
    }
}
#else
Polygon sample(const std::string& kind) {
    const int n = kind == "small" ? 64 : 200000;
    if (kind == "fallback") return fallback_case(n);
    const I r = kind == "narrow" ? 14000 : kind == "threshold" ? 14001 : limit;
    std::mt19937_64 rng(seed);
    std::uniform_int_distribution<I> coord(kind == "threshold" ? -14000 : -r, r);
    Polygon p(n);
    if (kind == "disk") {
        for (auto& a : p) {
            do a = {coord(rng), coord(rng)}; while (a.x * a.x + a.y * a.y > r * r);
        }
    } else if (kind == "line") {
        for (auto& a : p) {
            I t = coord(rng);
            a = {t, -t};
        }
    } else if (kind == "circle") {
        const I k = r / 5;
        Polygon ring{{5 * k, 0}, {3 * k, 4 * k}, {0, 5 * k}, {-3 * k, 4 * k},
                     {-5 * k, 0}, {-3 * k, -4 * k}, {0, -5 * k}, {3 * k, -4 * k}};
        for (int i = 0; i < n; ++i) p[i] = ring[i % ring.size()];
        std::shuffle(p.begin(), p.end(), rng);
    } else if (kind == "rim") {
        // Nonintegral doubled center. Almost every point needs the exact correction.
        p[0] = {0, r};
        p[1] = {0, -r};
        p[2] = {r, 1};
        for (int i = 3; i < n; ++i) {
            I x = 1 + I(rng() % (r - 1)), y = floor_sqrt(r * r - x * x);
            p[i] = {x, i % 2 ? y : -y};
        }
    } else {
        for (int i = 0; i < n; ++i) {
            p[i] = kind == "duplicates" && i >= 256 ? p[i % 256] : Point{coord(rng), coord(rng)};
        }
        if (kind == "threshold" || kind == "narrow") {
            p[0] = {-14000, 0};
            p[1] = {r, 0};
        }
    }
    return p;
}

void run(const std::string& kind, bool timed) {
    using Clock = std::chrono::steady_clock;
    const auto p = sample(kind);
    std::vector<CircleSupport> results(kind == "small" ? 2048 : 8);
    const auto start = timed ? Clock::now() : Clock::time_point{};
    for (unsigned i = 0; i < results.size(); ++i) {
        results[i] = minimum_enclosing_circle(p, seed + i).value();
    }
    const auto stop = timed ? Clock::now() : Clock::time_point{};
    std::uint64_t expected = 0;
    for (const auto& c : results) {
        std::uint64_t hash = 0;
        for (auto a : p) {
            auto side = contains(c, a);
            check(side != OUTSIDE);
            hash = hash * 1000003 + (side == BOUNDARY);
        }
        if (&c == &results.front()) expected = hash;
        check(hash == expected);
    }
    std::cout << kind << ',' << p.size() << ',' << results.size() << ',' << expected;
    if (timed) std::cout << ',' << std::chrono::duration_cast<std::chrono::microseconds>(stop - start).count();
    std::cout << '\n';
}
#endif
} // namespace

#ifndef MEC_BENCH
int main() {
    regression();
    std::cout << "Integer minimum enclosing circle checks passed.\n";
}
#else
int main(int argc, char** argv) {
    if (argc != 2) return 1;
    const bool timed = std::string(argv[1]) == "--bench";
    if (!timed && std::string(argv[1]) != "--check") return 1;
    std::cout << "case,n,repetitions,boundary_hash" << (timed ? ",batch_us\n" : "\n");
    for (auto kind : {"uniform", "disk", "line", "duplicates", "circle", "rim",
                      "narrow", "threshold", "small", "fallback"}) run(kind, timed);
}
#endif
