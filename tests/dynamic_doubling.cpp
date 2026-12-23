#include "../Algorithm/DynamicDoubling.hpp"
#include "../Graph/DynamicFunctionalGraph.hpp"

#include <algorithm>
#include <cassert>
#include <cstdint>
#include <iostream>
#include <limits>
#include <numeric>
#include <optional>
#include <random>
#include <stdexcept>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

namespace {
using K = std::uint64_t;
constexpr K max_k = std::numeric_limits<K>::max();

// Neither commutative nor necessarily invertible. No default constructor.
struct Affine {
    K a, b;
    Affine() = delete;
    Affine(K a, K b) : a(a), b(b) {}
    bool operator==(Affine x) const { return a == x.a && b == x.b; }
};
Affine compose(Affine x, Affine y) {
    return {y.a * x.a % 1000003, (y.a * x.b + y.b) % 1000003};
}
Affine id() { return {1, 0}; }
K add(K a, K b) { return a + b; }
K zero() { return 0; }
using Plain = DynamicFunctionalGraph<>;
using Weighted = DynamicDoubling<Affine, compose, id>;
using Sum = DynamicFunctionalGraph<K, add, zero>;

template<class F>
void invalid(F f) {
    bool caught = false;
    try { f(); } catch (const std::logic_error&) { caught = true; }
    assert(caught);
}

// Independent oracle: follow individual edges until termination or first repeat.
struct Walk {
    std::vector<int> position, order;
    int entry, depth, period;

    Walk(const std::vector<int>& p, int v) : position(p.size(), -1) {
        while (v != -1 && position[v] == -1) {
            position[v] = int(order.size());
            order.push_back(v);
            v = p[v];
        }
        entry = v;
        depth = v == -1 ? -1 : position[v];
        period = v == -1 ? 0 : int(order.size()) - depth;
    }
    int to(K k) const {
        if (k < order.size()) return order[k];
        return period == 0 ? -1 : order[depth + (k - depth) % period];
    }
    Affine prod(const std::vector<Affine>& a, K k) const {
        Affine ans = id();
        K cut = period == 0 ? order.size() : K(depth);
        for (K i = 0; i < std::min(k, cut); ++i) ans = compose(ans, a[order[i]]);
        if (!period || k <= cut) return ans;
        k -= cut;
        Affine lap = id();
        for (int i = 0; i < period; ++i) lap = compose(lap, a[order[depth + i]]);
        for (K turns = k / period; turns; turns >>= 1) {
            if (turns & 1) ans = compose(ans, lap);
            lap = compose(lap, lap);
        }
        for (K i = 0; i < k % period; ++i) ans = compose(ans, a[order[depth + i]]);
        return ans;
    }
};

int meeting(const std::vector<int>& p, int u, int v) {
    // After N steps the surviving walkers are on cycles. Their phase is fixed.
    for (int t = 0; t <= int(p.size()) && u != -1 && v != -1; ++t) {
        if (u == v) return t;
        u = p[u];
        v = p[v];
    }
    return -1;
}

void check_vertex(Plain& g, const std::vector<int>& p, int v, const Walk& walk) {
    assert(g.next_vertex(v) == p[v]);
    assert(g.orbit_size(v) == int(walk.order.size()));
    assert(g.get_orbit(v) == walk.order);
    assert(g.cycle_entry(v) == walk.entry);
    assert(g.dist_to_cycle(v) == walk.depth);
    assert(g.is_on_cycle(v) == (walk.depth == 0));
    assert(g.cycle_size(v) == walk.period);
    assert(g.jump(v, max_k) == walk.to(max_k));
    assert(g.to(v, max_k - 1) == walk.to(max_k - 1));
}

void check_pair(Plain& g, const std::vector<int>& p, int v, int w, const Walk& walk) {
    int end = Walk(p, w).order.back();
    assert(g.same_component(v, w) == (walk.position[end] != -1));
    assert(g.dist(v, w) == walk.position[w]);
    assert(g.reachable(v, w) == (walk.position[w] != -1));
    assert(g.first_meeting(v, w) == meeting(p, v, w));
}

void exhaustive_rewiring() {
    // All (N+1)^N partial functions for N <= 4 and every single-edge replacement.
    for (int n = 1; n <= 4; ++n) {
        int count = 1;
        for (int i = 0; i < n; ++i) count *= n + 1;
        for (int mask = 0; mask < count; ++mask) {
            int x = mask;
            std::vector<int> p(n);
            for (int& v : p) { v = x % (n + 1) - 1; x /= n + 1; }
            Plain g(p);
            for (int i = 0; i < n; ++i) {
                int old = p[i];
                for (int target = -1; target < n; ++target) {
                    g.set_next(i, target);
                    p[i] = target;
                    for (int v = 0; v < n; ++v) {
                        Walk walk(p, v);
                        check_vertex(g, p, v, walk);
                        for (int w = 0; w < n; ++w) check_pair(g, p, v, w, walk);
                    }
                    p[i] = old;
                    g.set_next(i, old);
                }
            }
        }
    }
}

void boundaries() {
    DynamicDoubling<> empty(std::vector<int>{});
    assert(empty.size() == 0 && empty.to(-1, max_k) == -1);
    assert(empty.get_path(-1, max_k).empty() && empty.next_vertex(-1) == -1);
    invalid([&]{ empty.set_next(-1, -1); });
    invalid([&]{ empty.to(0, 0); });
    invalid([]{ Plain bad(std::vector<int>{1}); });
    invalid([]{ Plain bad(std::vector<int>{-2}); });
    invalid([]{ Weighted bad({0}, {}); });

    Weighted db({1, 2, 0}, {{2, 3}, {7, 11}, {0, 5}});
    invalid([&]{ db.set_value(-1, id()); });
    invalid([&]{ db.set_next(0, -2); });
    invalid([&]{ db.set_next(1, 3); });
    invalid([&]{ db.set_next(3, 1); });
    invalid([&]{ db.dist(-1, 0); });
    invalid([&]{ db.same_component(0, -1); });
    invalid([&]{ db.first_meeting(0, 3); });
    invalid([&]{ db.cycle_size(-1); });
    invalid([&]{ db.prod(0, K(2), K(1)); });
    invalid([&]{ db.to(0, -1); });
    invalid([&]{ db.jump(0, -1); });
    invalid([&]{ db.prod(0, -1, max_k); });
    invalid([&]{ db.get_path(0, -1); });
    assert(db.jump(0, 3) == std::make_pair(0, Affine(0, 5)));
    assert(db.jump(-1, max_k) == std::make_pair(-1, id()));
    db.build({1, -1}, {{2, 3}, {7, 11}});
    assert(db.size() == 2 && db.to(0, 2) == -1);
    assert(db.prod(0, max_k) == Affine(14, 32));
    assert(db.prod(0, max_k - 1, max_k) == id());
    assert(db.get_path(0, max_k) == std::vector<int>({0, 1}));
    db.build({}, {});
    assert(db.size() == 0);

    Sum guarded({1, 2, -1}, {1, 1, 1});
    invalid([&] {
        guarded.max_right(0, [&](K x) { return x <= K(guarded.orbit_size(2)); }, 3);
    });
    assert(guarded.prod(0, 3) == 3); // guard must be released on exceptions
    Sum one({0}, {1});
    auto under = [](K x) { return x < max_k; };
    auto any = [](K) { return true; };
    auto none = [](K) { return false; };
    assert(one.max_right_jump(0, under, max_k) == std::make_tuple(max_k - 1, 0, max_k - 1));
    assert(one.first_false(0, under, max_k) == max_k);
    assert(one.min_steps(0, [](K x) { return x == max_k; }, max_k) == max_k);
    assert(one.max_right(0, any, max_k) == max_k);
    assert(!one.first_false(0, any, max_k));
    assert(!one.min_steps(0, none, max_k));
    assert(one.min_steps(0, any, 0) == 0);
    invalid([&]{ one.max_right(0, none, 0); });
    invalid([&]{ one.max_right(0, any, -1); });
    invalid([&]{ one.min_steps(0, any, -1); });
    one.set_next(0, -1);
    assert(one.max_right_jump(0, under, max_k) == std::make_tuple(max_k, -1, K(1)));
    assert(!one.first_false(0, under, max_k));
    one.set_next(0, 0);
    one.set_value(0, 0);
    assert(one.max_right_jump(0, under, max_k) == std::make_tuple(max_k, 0, K(0)));
}

std::string concat(const std::string& x, const std::string& y) { return x + y; }
std::string empty_string() { return {}; }

void noncommutative_search() {
    DynamicDoubling<std::string, concat, empty_string> db({1, 2, 3, 1}, {"a", "b", "c", "d"});
    const auto& view = db;
    const std::string target = "abcdbcdb";
    auto matches = [&](const std::string& s) { return target.compare(0, s.size(), s) == 0; };
    assert(view.max_right_jump(0, matches, 64) == std::make_tuple(K(8), 2, target));
    assert(view.first_false(0, matches, 64) == 9);
    db.set_value(2, "X");
    assert(view.max_right_jump(0, matches, 64) == std::make_tuple(K(2), 2, std::string("ab")));
    db.set_next(1, -1);
    assert(view.max_right_jump(0, matches, 64) == std::make_tuple(K(64), -1, std::string("ab")));
    assert(view.jump(0, 64) == std::make_pair(-1, std::string("ab")));
}

void mixed_updates() {
    std::mt19937_64 rng(0x14abedcafeULL);
    auto affine = [&] { return Affine(rng() % 53, rng() % 1000003); };
    for (int trial = 0; trial < 70; ++trial) {
        const int n = 1 + rng() % 38;
        std::vector<int> p(n);
        std::vector<Affine> a;
        std::vector<K> costs(n);
        for (int i = 0; i < n; ++i) {
            p[i] = int(rng() % (n + 1)) - 1;
            a.push_back(affine());
            costs[i] = rng() % 6;
        }
        Plain g(p);
        Weighted db(p, a);
        Sum sum(p, costs);
        for (int it = 0; it < 240; ++it) {
            int at = rng() % n;
            if (rng() % 3) {
                int u = int(rng() % (n + 1)) - 1;
                if (it % 11 == 0) u = -1;
                if (it % 17 == 0) u = at;
                g.set_next(at, u);
                db.set_next(at, u);
                sum.set_next(at, u);
                p[at] = u;
            } else {
                a[at] = affine();
                costs[at] = rng() % 6;
                db.set_value(at, a[at]);
                sum.set_value(at, costs[at]);
            }

            int v = it % 2 ? rng() % n : at;
            int w = rng() % n;
            Walk walk(p, v);
            check_vertex(g, p, v, walk);
            check_pair(g, p, v, w, walk);
            assert(db.dist(v, w) == walk.position[w]);
            assert(db.first_meeting(v, w) == meeting(p, v, w));
            K limit = rng() % (4 * n + 1);
            std::vector<int> path;
            for (K i = 0; i <= limit && walk.to(i) != -1; ++i) path.push_back(walk.to(i));
            assert(db.get_path(v, limit) == path);
            K k = it % 3 == 0 ? max_k : (it % 3 == 1 ? rng() : limit);
            K l = k == max_k ? rng() : rng() % (k + 1);
            auto expected = std::make_pair(walk.to(k), walk.prod(a, k));
            assert(db.jump(v, k) == expected);
            assert(db.prod(v, k) == expected.second);
            assert(db.prod(v, l, k) == Walk(p, walk.to(l)).prod(a, k - l));
            assert(db.prod(v, k, k) == id());

            // Include zero costs, termination, and thresholds reached exactly.
            K budget = rng() % (2 * n + 1), used = 0, acc = 0;
            while (used < limit) {
                int u = walk.to(used);
                if (u != -1 && acc + costs[u] > budget) break;
                if (u != -1) acc += costs[u];
                ++used;
            }
            auto fits = [&](K x) { return x <= budget; };
            auto first = used == limit ? std::optional<K>() : std::optional<K>(used + 1);
            assert(sum.max_right(v, fits, limit) == used);
            assert(sum.max_right_jump(v, fits, limit) == std::make_tuple(used, walk.to(used), acc));
            assert(sum.first_false(v, fits, limit) == first);
            assert(sum.min_steps(v, [&](K x) { return x > budget; }, limit) == first);
        }
    }
}

void deep_paths() {
    const int n = 200000;
    std::vector<int> p(n);
    std::iota(p.begin(), p.end(), 1);
    p.back() = -1;
    Sum g(p, std::vector<K>(n, 1));
    assert(g.jump(0, max_k) == std::make_pair(-1, K(n)));
    assert(g.to(0, n - 1) == n - 1);
    assert(g.first_meeting(0, 1) == -1);
    g.set_next(n - 1, 0);
    assert(g.cycle_size(n / 2) == n);
    assert(g.jump(0, max_k) == std::make_pair(int(max_k % n), max_k));
    assert(g.max_right(0, [](K x) { return x <= max_k - 5; }, max_k) == max_k - 5);
    assert(g.first_meeting(0, 1) == -1);
    g.set_next(n / 2, -1);
    assert(g.orbit_size(n / 2 + 1) == n);
    assert(g.to(n / 2 + 1, n - 1) == n / 2);
    assert(g.prod(n / 2 + 1, n - 1, max_k) == 1);
    g.set_next(n / 2, n / 2);
    assert(g.first_meeting(n / 2 + 1, n / 2) == n - 1);
    g.set_value(n / 2, 0);
    assert(g.prod(n / 2 + 1, max_k) == n - 1);
    // Alternating a long path and a long cycle should not trigger global rebuilds.
    for (int i = 0; i < 2000; ++i) {
        g.set_next(n / 2, i % 2 == 0 ? -1 : n / 2 + 1);
        assert(g.cycle_size(0) == (i % 2 == 0 ? 0 : n));
        assert(g.dist(n / 2 + 1, n / 2) == n - 1);
    }
}
} // namespace

int main() {
    boundaries();
    exhaustive_rewiring();
    noncommutative_search();
    mixed_updates();
    deep_paths();
    std::cout << "Dynamic doubling tests passed\n";
}
