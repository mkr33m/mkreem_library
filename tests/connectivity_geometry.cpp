#include "../Others/macros.hpp"

static_assert(tbit(1 | 0, 1) == 0 && bit(1 | 0, 1) == 0);
static_assert(bit(12, 2) == 4 && tbit(12, 2) == 1 && bit(1LL << 62, 62) == (1LL << 62));
static_assert(inr(0, false ? -1 : 0, 1) && !inr(0, 1, 1) && einr(0, 1, 1));
static_assert(LLMAX == LLONG_MAX && LLMIN == LLONG_MIN);

static void check_helpers() {
    VVC(x, int, 3, 2, 1);
    assert(x[2][1] == 1);
    VC(v, long long, 3, 6);
    v[1] = 3;
    UNIQUE(v);
    assert(v.size() == 2 && lwb(v, 4) == 1 && upb(v, 6) == 2);
    minpq<int> q;
    q.push(2);
    q.push(1);
    assert(q.top() == 1);
    int i = 0;
    assert(inr(0, i++, 1) && i == 1);
}

#include "../DataStructure/FenwickTree.hpp"
#include "../Graph/Graph.hpp"
#include "../Graph/OfflineDynamicConnectivity.hpp"
#include "../Geometry/geometry.hpp"
#include "../Geometry/geometry_integer.hpp"

#include <random>
#include <set>

static std::mt19937 rng(7789);
static int pick(int n) { return int(rng() % n); }

static void check_scc() {
    Graph<> h(2);
    h.add_edge(0, 1);
    h.add_edge(0, h[0][0].to);
    h.add_edge(h[0][0].from, h[0][1].to);
    assert(h[1].size() == 3 && h[1][2].to == 0 && h.scc().same(0, 1));
    for (int t = 0; t < 1600; ++t) {
        int n = pick(17);
        Graph<> g(n);
        std::vector<std::vector<int>> reach(n, std::vector<int>(n));
        for (int i = n ? pick(1 + 4 * n) : 0; i; --i) {
            int a = pick(n), b = pick(n);
            g.add_directed_edge(a, b);
            reach[a][b] = 1;
        }
        for (int k = 0; k < n; ++k)
            for (int i = 0; i < n; ++i)
                for (int j = 0; j < n; ++j)
                    reach[i][j] |= reach[i][k] & reach[k][j];
        auto s = g.scc(), all_edges = g.scc(false);
        auto cyc = s.can_reach_cycle();
        auto [k, ids] = g.scc_ids();
        assert(s.size() == k && ids == s.id && ids == all_edges.id);
        std::vector<std::multiset<int>> adj(k);
        std::vector<int> seen(n);
        for (int c = 0; c < k; ++c) {
            assert(!s.groups[c].empty());
            for (int v : s.groups[c]) {
                assert(s.id[v] == c && ++seen[v] == 1);
                bool can = false;
                for (int w = 0; w < n; ++w) {
                    assert(s.same(v, w) == (v == w || (reach[v][w] && reach[w][v])));
                    if (reach[v][w] && reach[w][w]) can = true;
                }
                assert(cyc[c] == can && s.has_cycle[c] == bool(reach[v][v]));
                for (const auto& e : g[v]) {
                    int j = ids[e.to];
                    assert(c <= j);
                    if (c != j) adj[c].insert(j);
                }
            }
            std::set<int> unique(adj[c].begin(), adj[c].end());
            assert(unique.size() == s.dag[c].size());
            assert(unique == std::set<int>(s.dag[c].begin(), s.dag[c].end()));
            assert(adj[c] == std::multiset<int>(all_edges.dag[c].begin(), all_edges.dag[c].end()));
        }
        for (int v : seen) assert(v == 1);
    }

    int n = 200000;
    Graph<> path(n);
    for (int i = 1; i < n; ++i) path.add_directed_edge(i - 1, i);
    assert(path.scc_ids().first == n);
    path.add_directed_edge(n - 1, 0);
    assert(path.scc().size() == 1);
}

static void check_connectivity() {
    OfflineDynamicConnectivity empty(0);
    assert(empty.solve().empty());
    empty.query_component_count();
    assert(empty.solve()[0] == 0);
    for (int it = 0; it < 450; ++it) {
        int n = 1 + pick(12);
        std::vector<long long> a(n), ans;
        for (auto& x : a) x = pick(99) - 49;
        OfflineDynamicConnectivity dc(a);
        std::vector<std::vector<int>> edges(n, std::vector<int>(n));
        std::vector<int> counts;
        for (int t = 0; t < 160; ++t) {
            int u = pick(n), v = pick(n), type = pick(10);
            auto& mult = edges[std::min(u, v)][std::max(u, v)];
            if (type < 3) {
                dc.add_edge(u, v);
                ++mult;
            } else if (type < 5) {
                bool removed = dc.remove_edge(v, u);
                assert(removed == (mult > 0));
                if (removed) --mult;
            } else if (type == 5) {
                int x = pick(101) - 50;
                dc.add_value(u, x);
                a[u] += x;
            } else {
                std::vector<int> label(n, -1);
                int count = 0;
                for (int x = 0; x < n; ++x) {
                    if (label[x] >= 0) continue;
                    std::vector<int> queue{x};
                    label[x] = count++;
                    for (std::size_t j = 0; j < queue.size(); ++j) {
                        int y = queue[j];
                        for (int z = 0; z < n; ++z) {
                            if (label[z] >= 0 || !(edges[y][z] || edges[z][y])) continue;
                            label[z] = label[x];
                            queue.push_back(z);
                        }
                    }
                }
                counts.push_back(count);
                int id = int(ans.size());
                if (type == 6) {
                    assert(dc.query(u, v) == id);
                    ans.push_back(label[u] == label[v]);
                } else if (type == 7) {
                    assert(dc.query_component_count() == id);
                    ans.push_back(count);
                } else if (type == 8 || it % 3 == 0) {
                    assert(dc.query_size(u) == id);
                    ans.push_back(std::count(label.begin(), label.end(), label[u]));
                } else {
                    assert(dc.query_sum(u) == id);
                    long long sum = 0;
                    for (int x = 0; x < n; ++x) if (label[x] == label[u]) sum += a[x];
                    ans.push_back(sum);
                }
            }
            if (t == 64) assert(dc.solve() == ans);
        }
        assert(dc.solve() == ans && dc.solve() == ans);
        int calls = 0;
        dc.for_each_query([&](int i, const RollbackUnionFind& uf) {
            assert(i == calls++ && counts[i] == uf.component_count());
        });
        assert(calls == dc.query_count());
    }
}

static void check_geometry() {
    using namespace geom;
    for (int sign : {-1, 1}) {
        Segment s({0, 0}, {1, 0});
        if (sign == -1) std::swap(s.a, s.b);
        Circle c({1 + 5e-8L, 0}, 1e-8L);
        assert(cross_point(c, s).empty() && !is_intersect(c, s));
        assert(cross_point(Circle({1 + 1e-8L, 0}, 1e-8L), s).size() == 1);
        assert(cross_point(Circle({1 - 2e-8L, 0}, 1e-8L), s).size() == 2);
        assert(cross_point(Circle({1, 0}, 0), s).size() == 1);
    }
    for (int it = 0; it < 1500; ++it) {
        geom_int::Polygon points(pick(25));
        for (auto& v : points) v = {pick(21) - 10, pick(21) - 10};
        auto h = geom_int::convex_hull(points);
        if (it & 1) std::reverse(h.begin(), h.end());
        for (auto p : h) assert(geom_int::convex_contains(h, p) == geom_int::BOUNDARY);
        for (int j = 0; j < 65; ++j) {
            geom_int::Point p{pick(25) - 12, pick(25) - 12};
            assert(geom_int::convex_contains(h, p) == geom_int::contains(h, p));
        }
    }
    constexpr long long b = 4000000000LL;
    geom_int::Polygon square{{-b, -b}, {b, -b}, {b, b}, {-b, b}};
    assert(geom_int::convex_contains(square, {0, 0}) == geom_int::INSIDE);
}

int main() {
    FenwickTree<long long> bit(2);
    bit.add(0, 1);
    assert(bit.sum(2) == 1);
    check_helpers();
    check_scc();
    check_connectivity();
    check_geometry();
}
