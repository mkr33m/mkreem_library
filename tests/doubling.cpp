#include "../Algorithm/Doubling.hpp"
#include "../Algorithm/SparseDoubling.hpp"
#include "../Algorithm/LazyDoubling.hpp"
#include "../Algorithm/BidirectionalDoubling.hpp"
#include "../Graph/FunctionalGraph.hpp"
#include "../Graph/FunctionalGraphMonoid.hpp"
#include "../Graph/FunctionalGraphGroup.hpp"
#include "../Graph/TreeDoubling.hpp"
#include <cassert>
#include <iostream>
#include <numeric>
#include <random>
#include <string>

using K = std::uint64_t;
constexpr K huge = std::numeric_limits<K>::max();
int add(int a, int b) { return a + b; }
int zero() { return 0; }
K uadd(K a, K b) { return a + b; }
K uzero() { return 0; }
std::string cat(const std::string& a, const std::string& b) { return a + b; }
std::string empty() { return ""; }

// An explicitly non-default-constructible, noncommutative group.
struct Affine {
    int a, b;
    Affine() = delete;
    Affine(int a, int b) : a(a), b(b) {}
    bool operator==(const Affine& x) const { return a == x.a && b == x.b; }
};
Affine compose(Affine x, Affine y) { return {y.a * x.a % 101, (y.a * x.b + y.b) % 101}; }
Affine id() { return {1, 0}; }
Affine inverse(Affine x) {
    int a = 1;
    while (a * x.a % 101 != 1) ++a;
    return {a, (101 - a * x.b % 101) % 101};
}
template<class F> void invalid(F f) {
    bool caught = false;
    try { f(); } catch (const std::logic_error&) { caught = true; }
    assert(caught);
}

void boundaries() {
    Doubling<> p(std::vector<int>{1, -1}, 0);
    assert(p.N == 2 && p.size() == 2 && p.levels() == 1 && p.max_k() == 0);
    assert(p.next_vertex(1) == -1 && p.to(0, 0) == 0);
    invalid([&]{ p.to(0, 1); });
    invalid([&]{ p.to(2, 0); });
    invalid([&]{ p.to(0, -1); });
    invalid([&]{ p.reserve(-1); });
    p.reserve(2);
    assert(p.levels() == 2 && p.to(0, 2) == -1);
    p.reserve(huge);
    assert(p.levels() == 64 && p.to(0, huge) == -1);
    assert(p.get_path(0, huge) == std::vector<int>({0, 1}));
    p.reserve(1);
    assert(p.max_k() == huge);
    p.build(p.next[0], 1);
    assert(p.max_k() == 1 && p.levels() == 1 && p.to_all(1) == std::vector<int>({1, -1}));
    invalid([&]{ p.build({-2}); });
    Doubling<> empty_d({}, 0);
    assert(empty_d.to_all(0).empty());
    assert(empty_d.get_path(-1, 0).empty());
    Doubling<> legacy = std::vector<int>{0};
    assert(legacy.levels() == 60 && legacy.to(0, (K(1) << 60) - 1) == 0);
    legacy.reserve(huge);
    assert(legacy.to(0, huge) == 0);
    const Doubling<K, uadd, uzero> one({0}, {1}, huge);
    assert(one.prod(0, huge) == huge);
    assert(one.prod(0, huge - 2, huge) == 2);
    assert(one.max_right(0, [](K x){ return x < huge; }, huge) == huge - 1);
    assert(one.first_false(0, [](K x){ return x < huge; }, huge) == huge);
    assert(!one.first_false(0, [](K){ return true; }, huge));
    assert(one.min_steps(0, [](K x){ return x == huge; }, huge) == huge);
    assert(one.min_steps(0, [](K){ return true; }, 0) == 0);
    assert(!one.min_steps(0, [](K){ return false; }, huge));
    invalid([&]{ one.prod(0, 2, 1); });
    invalid([&]{ one.prod(0, -1); });
    invalid([&]{ one.prod(0, -1, 1); });
    invalid([&]{ one.max_right(0, [](K){ return false; }, 0); });
    Doubling<Affine, compose, id> a({1, -1}, {{2, 3}, {5, 7}}, 1);
    a.reserve(huge);
    assert(a.prod(0, huge) == compose({2, 3}, {5, 7}));
    assert(a.prod(-1, huge) == id());
    assert(a.db[0][0] == Affine(2, 3));
    a.build(a.next[0], a.db[0], 0);
    assert(a.prod(0, 0) == id());
    invalid([&]{ a.build({0}, {}); });
    FunctionalGraph fg(std::vector<int>{});
    assert(fg.get_cycles().empty());
    invalid([&]{ fg.build({-1}); });
    BidirectionalDoubling<> perm({1, 2, 0}, huge);
    assert(perm.to(0, std::numeric_limits<std::int64_t>::min()) == 1);
    assert(perm.to_forward(0, huge) == 0 && perm.to_backward(0, huge) == 0);
    invalid([]{ BidirectionalDoubling<> bad({0, 0}); });
    Tree<int> neg_tree(2);
    neg_tree.add_edge(0, 1, -1);
    neg_tree.build();
    TreeDoubling<> neg_db(neg_tree);
    invalid([&]{ neg_db.weighted_ancestor(1, 1); });
    int calls = 0;
    const LazyDoubling<> lazy(10, [&](int x){ ++calls; return x; });
    assert(calls == 0 && lazy.to(2, 0) == 2 && calls == 0);
    assert(lazy.to(2, huge) == 2 && calls == 1 && lazy.cached_entries() == 64);
    invalid([]{ LazyDoubling<> bad(3, [](int){ return 3; }); bad.to(0, 1); });
    const SparseDoubling<std::string> sparse([](const std::string& s){
        return s == "alpha" ? std::string("beta") : std::string("alpha");
    });
    assert(sparse.to("alpha", huge) == "beta");
}

void dense(std::mt19937& rng) {
    for (int it = 0; it < 180; ++it) {
        int n = 1 + rng() % 24;
        std::vector<int> p(n), a(n);
        std::vector<std::string> s(n);
        for (int i = 0; i < n; ++i) {
            p[i] = int(rng() % (n + 1)) - 1; a[i] = rng() % 6;
            s[i] = char('a' + i);
        }
        const Doubling<int, add, zero> db(p, a, 140);
        const Doubling<std::string, cat, empty> str(p, s, 140);
        LazyDoubling<std::string, cat, empty> lazy(p, s);
        const SparseDoubling<int, int, add, zero> sparse(
            [&](int v){ return v == -1 ? -1 : p[v]; },
            [&](int v){ return v == -1 ? 0 : a[v]; });
        for (int j = 0; j < 35; ++j) {
            int v = rng() % n, r = rng() % 141, l = rng() % (r + 1), x = rng() % 200;
            std::vector<int> path, sums(141);
            std::string all, range;
            int u = v;
            for (int k = 0; k <= 140; ++k) {
                if (k <= r && u != -1) path.push_back(u);
                if (k == r) {
                    assert(db.to(v, r) == u);
                    assert(db.get_path(v, r) == path);
                    assert(db.jump(v, r) == std::make_pair(u, sums[k]));
                    assert(str.jump(v, r) == std::make_pair(u, all));
                    assert(lazy.jump(v, r) == str.jump(v, r));
                    assert(sparse.jump(v, r) == db.jump(v, r));
                    assert(str.prod(v, l, r) == range);
                }
                if (k == 140) break;
                sums[k + 1] = sums[k];
                if (u != -1) {
                    sums[k + 1] += a[u];
                    all += s[u];
                    if (l <= k && k < r) range += s[u];
                    u = p[u];
                }
            }
            int best = 0;
            while (best < r && sums[best + 1] <= x) ++best;
            auto pred = [&](int z){ return z <= x; };
            auto [steps, end, acc] = db.max_right_jump(v, pred, r);
            assert(steps == K(best) && end == db.to(v, best) && acc == sums[best]);
            assert(db.max_right(v, pred, r) == steps);
            auto first = db.first_false(v, pred, r);
            assert(first == (best == r ? std::optional<K>() : std::optional<K>(best + 1)));
            assert(db.min_steps(v, [&](int z){ return z > x; }, r) == first);
            auto dest = db.to_all(r);
            auto prod = db.prod_all(r);
            auto jump = db.jump_all(r);
            for (int i = 0; i < n; ++i) {
                assert(dest[i] == db.to(i, r) && prod[i] == db.prod(i, r));
                assert(jump[i] == db.jump(i, r));
            }
        }
        lazy.clear_cache();
        assert(lazy.cached_entries() == 0);
    }
}

void graphs(std::mt19937& rng) {
    for (int it = 0; it < 240; ++it) {
        int n = 1 + rng() % 45;
        std::vector<int> p(n);
        std::vector<Affine> a;
        for (int i = 0; i < n; ++i) {
            p[i] = rng() % n;
            a.emplace_back(1 + rng() % 100, rng() % 101);
        }
        const FunctionalGraph fg(p);
        const FunctionalGraphMonoid<Affine, compose, id> mon(p, a);
        const FunctionalGraphGroup<Affine, compose, id, inverse> grp(p, a);
        const Doubling<Affine, compose, id> db(p, a, huge);
        for (int v = 0; v < n; ++v) {
            std::vector<int> orbit, dist(n, -1);
            int u = v;
            while (dist[u] == -1) {
                dist[u] = static_cast<int>(orbit.size());
                orbit.push_back(u);
                u = p[u];
            }
            int d = dist[u], c = static_cast<int>(orbit.size()) - d;
            assert(fg.get_orbit(v) == orbit && fg.orbit_size(v) == int(orbit.size()));
            assert(fg.dist_to_cycle(v) == d && fg.cycle_entry(v) == u);
            assert(fg.cycle_size(v) == c && fg.is_on_cycle(v) == (d == 0));
            assert(fg.get_cycle(fg.cycle_id(v))[fg.cycle_pos(v)] == u);
            int component = 0;
            for (int w = 0; w < n; ++w) {
                assert(fg.dist(v, w) == dist[w] && fg.reachable(v, w) == (dist[w] != -1));
                int z = w;
                for (int t = 0; t < n; ++t) z = p[z];
                bool same = dist[z] != -1;
                assert(fg.same_component(v, w) == same);
                assert((fg.component_id(v) == fg.component_id(w)) == same);
                component += same;
                int x = v, y = w, t = 0;
                while (t < n && x != y) { x = p[x]; y = p[y]; ++t; }
                assert(fg.first_meeting(v, w) == (x == y ? t : -1));
            }
            assert(fg.component_size(v) == component);
            for (K k : {K(0), K(rng() % 250), K(1) << 63, huge, huge - K(rng() % 1000)}) {
                int target = orbit[k < K(d) ? k : d + (k - d) % c];
                assert(fg.jump(v, k) == target);
                assert(mon.jump(v, k) == db.jump(v, k));
                assert(grp.jump(v, k) == db.jump(v, k));
                K l = k / 3;
                assert(mon.prod(v, l, k) == db.prod(v, l, k));
                assert(grp.prod(v, l, k) == db.prod(v, l, k));
            }
            Affine acc = id();
            u = v;
            for (int k = 0; k < 2*n; ++k) {
                assert(mon.prod(v, k) == acc && grp.prod(v, k) == acc);
                acc = compose(acc, a[u]);
                u = p[u];
            }
        }
    }
    const int n = 200000;
    std::vector<int> chain(n);
    std::iota(chain.begin(), chain.end(), 1);
    chain.back() = n - 1;
    const FunctionalGraph deep(chain);
    assert(deep.dist(0, n - 1) == n - 1 && deep.jump(0, huge) == n - 1);
    assert(deep.first_meeting(0, 1) == n - 1);
    chain.back() = 0;
    const FunctionalGraph cycle(chain);
    assert(cycle.cycle_size(0) == n && cycle.dist(0, n - 1) == n - 1);
    assert(cycle.jump(0, huge) == int(huge % n));
    assert(cycle.first_meeting(0, 1) == -1);
}

void trees_and_permutations(std::mt19937& rng) {
    for (int it = 0; it < 100; ++it) {
        int n = 1 + rng() % 35;
        Tree<int> tree(n);
        std::vector<int> cost(n), p(n, -1);
        std::vector<std::string> a(n), b(n);
        for (int i = 0; i < n; ++i) {
            a[i] = char('a' + i % 26); b[i] = char('A' + i % 26);
            if (i) { p[i] = rng() % i; cost[i] = rng() % 5; tree.add_edge(i, p[i], cost[i]); }
        }
        tree.build();
        const TreeDoubling<> plain(tree);
        const TreeDoubling<std::string, cat, empty> vert(tree, a);
        const auto edge = TreeDoubling<std::string, cat, empty>::from_edges(tree, a, b);
        for (int v = 0; v < n; ++v) {
            std::vector<int> chain;
            for (int u = v; u != -1; u = p[u]) chain.push_back(u);
            int d = static_cast<int>(chain.size()) - 1;
            assert(plain.kth_ancestor(v, huge) == -1);
            std::string acc;
            for (int k = 0; k <= d; ++k) {
                assert(vert.kth_ancestor(v, k) == chain[k]);
                assert(vert.ancestor_prod(v, k) == acc && edge.ancestor_prod(v, k) == acc);
                assert(vert.ancestor_jump(v, k) == std::make_pair(chain[k], acc));
                if (k) assert(vert.ancestor_prod(v, 1, k) == acc.substr(1));
                acc += a[chain[k]];
            }
            assert(vert.ancestor_prod(v, d + 1) == acc);
            int lim = rng() % 8;
            int steps = std::min(d, lim);
            assert(vert.max_right_ancestor(v, [&](const std::string& s){ return s.size() <= std::size_t(lim); }) == chain[steps]);
            int budget = rng() % 25, u = v, sum = 0;
            while (p[u] != -1 && sum + cost[u] <= budget) { sum += cost[u]; u = p[u]; }
            assert(plain.weighted_ancestor(v, budget) == u);
            for (int w = 0; w < n; ++w) {
                std::vector<int> rhs;
                for (int z = w; z != -1; z = p[z]) rhs.push_back(z);
                int l = d, r = static_cast<int>(rhs.size()) - 1, mid = 0;
                while (l >= 0 && r >= 0 && chain[l] == rhs[r]) { mid = chain[l]; --l; --r; }
                std::vector<int> path;
                std::string vp, ep;
                for (int j = 0; j <= l; ++j) { path.push_back(chain[j]); vp += a[chain[j]]; ep += a[chain[j]]; }
                path.push_back(mid); vp += a[mid];
                for (int j = r; j >= 0; --j) { path.push_back(rhs[j]); vp += a[rhs[j]]; ep += b[rhs[j]]; }
                assert(plain.lca(v, w) == mid && plain.dist(v, w) == int(path.size()) - 1);
                assert(plain.is_ancestor(v, w) == (v == mid));
                int weighted = 0;
                for (int j = 0; j <= l; ++j) weighted += cost[chain[j]];
                for (int j = 0; j <= r; ++j) weighted += cost[rhs[j]];
                assert(plain.weighted_dist(v, w) == weighted);
                assert(vert.path_prod(v, w) == vp && edge.path_prod(v, w) == ep);
                for (std::size_t j = 0; j < path.size(); ++j) assert(plain.jump(v, w, j) == path[j]);
                assert(plain.jump(v, w, path.size()) == -1);
            }
        }
        std::iota(p.begin(), p.end(), 0);
        std::shuffle(p.begin(), p.end(), rng);
        std::vector<int> q(n);
        for (int v = 0; v < n; ++v) q[p[v]] = v;
        const BidirectionalDoubling<std::string, cat, empty> perm(p, a, b, 100);
        for (int v = 0; v < n; ++v) for (int sign : {-1, 1}) {
            int u = v;
            std::string ans;
            for (int k = 0; k <= 100; ++k) {
                assert(perm.jump(v, sign*k) == std::make_pair(u, ans));
                assert(perm.to(v, sign*k) == u);
                ans += sign == 1 ? a[u] : b[u];
                u = sign == 1 ? p[u] : q[u];
            }
        }
    }
}
int main() {
    std::mt19937 rng(0x1234abcd);
    boundaries();
    dense(rng);
    graphs(rng);
    trees_and_permutations(rng);
    std::cout << "Doubling suite: all tests passed\n";
}
