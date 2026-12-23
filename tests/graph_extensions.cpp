#include "../Graph/Graph.hpp"
#include "../Graph/BipartiteMatching.hpp"
#include "../Graph/Lowlink.hpp"

#include <cassert>
#include <climits>
#include <numeric>
#include <random>
#include <set>

using G = Graph<int>;
using Vec = std::vector<int>;
static std::mt19937 rng(17391);

static int random_below(int n) { return static_cast<int>(rng() % n); }

static bool valid_order(const G& g, const Vec& order) {
    Vec pos(g.size());
    for (int i = 0; i < g.size(); ++i) pos[order[i]] = i;
    for (int i = 0; i < g.size(); ++i)
        for (const auto& e : g[i])
            if (pos[i] >= pos[e.to]) return false;
    return true;
}

static void check_cycle(const G& g, bool directed, bool exists) {
    auto cycle = g.find_cycle(directed);
    assert(!cycle.empty() == exists);
    assert(g.find_cycle().size() == cycle.size());
    std::set<int> vertices, ids;
    for (std::size_t i = 0; i < cycle.size(); ++i) {
        auto e = cycle[i];
        assert(e.to == cycle[(i + 1) % cycle.size()].from);
        assert(vertices.insert(e.from).second && ids.insert(e.id).second);
        assert(std::any_of(g[e.from].begin(), g[e.from].end(), [&](auto a) {
            return a.id == e.id && a.to == e.to;
        }));
    }
}

static void check_dag(const G& g) {
    int n = g.size();
    Vec perm(n), best;
    std::iota(perm.begin(), perm.end(), 0);
    int orders = 0;
    do {
        if (!valid_order(g, perm)) continue;
        if (orders++ == 0) best = perm;
        if (orders >= 2) break;
    } while (std::next_permutation(perm.begin(), perm.end()));
    for (bool lex : {false, true}) {
        auto t = g.topological_sort(lex);
        assert(t.is_dag == (orders != 0) && t.unique == (orders == 1));
        if (!orders) continue;
        assert(int(t.order.size()) == n && valid_order(g, t.order));
        if (lex) assert(t.order == best);
    }
    check_cycle(g, true, !orders);
    if (!orders) {
        try { g.dag_longest_path(); assert(false); }
        catch (const std::invalid_argument&) {}
        try { g.dag_path_count(0); assert(false); }
        catch (const std::invalid_argument&) {}
        return;
    }

    Vec longest(n);
    for (int start = 0; start < n; ++start) {
        Vec dist(n, INT_MIN);
        std::vector<long long> ways(n);
        auto dfs = [&](auto&& self, int v, int d) -> void {
            ++ways[v];
            dist[v] = std::max(dist[v], d);
            longest[v] = std::max(longest[v], d);
            for (auto e : g[v]) self(self, e.to, d + e.cost);
        };
        dfs(dfs, start, 0);
        auto [actual, prev] = g.dag_longest_path(start);
        assert(actual == dist && ways == g.dag_path_count(start));
        for (int v = 0; v < n; ++v) {
            if (dist[v] == INT_MIN) continue;
            int d = 0, u = start;
            for (auto e : g.path(start, v, prev)) {
                assert(e.from == u);
                u = e.to;
                d += e.cost;
            }
            assert(u == v && d == dist[v]);
        }
    }
    assert(g.dag_longest_path().first == longest);
}

// 辺数ごとの DP を基準に、多始点探索、距離、復元した経路を比較する。
static void check_nonnegative(const G& g, const Vec& sources, bool binary) {
    int n = g.size();
    Vec d(n, INT_MAX), steps(n, INT_MAX);
    std::vector<long long> ways(n);
    for (int s : sources) {
        d[s] = steps[s] = 0;
        ways[s] = 1;
    }
    for (int k = 0; k < n; ++k) {
        Vec next = d;
        for (int v = 0; v < n; ++v) {
            if (d[v] == INT_MAX) continue;
            for (auto e : g[v]) {
                next[e.to] = std::min(next[e.to], d[v] + e.cost);
                if (steps[v] != k) continue;
                steps[e.to] = std::min(steps[e.to], k + 1);
                if (steps[e.to] == k + 1) ways[e.to] += ways[v];
            }
        }
        d.swap(next);
    }
    auto [hops, cnt] = g.count_shortest_paths(sources);
    assert(steps == hops && cnt == ways);
    auto check = [&](const G::Paths& result, bool unit) {
        assert(result.first == (unit ? steps : d));
        for (int v = 0; v < n; ++v) {
            auto route = g.path(v, result.second);
            if (d[v] == INT_MAX) {
                assert(route.empty());
                continue;
            }
            int u = route.empty() ? v : route.front().from;
            assert(std::find(sources.begin(), sources.end(), u) != sources.end());
            int total = 0;
            for (auto e : route) {
                assert(e.from == u);
                total += unit ? 1 : e.cost;
                u = e.to;
            }
            assert(u == v && total == result.first[v]);
        }
    };
    check(g.BFS(sources), true);
    check(g.Dijkstra(sources), false);
    if (binary) check(g.BFS01(sources), false);
}

static void check_distances(const G& g) {
    int n = g.size();
    const long long hole = 1LL << 50;
    std::vector<std::vector<long long>> d(n, std::vector<long long>(n, hole));
    auto rev = g.reversed();
    for (int i = 0; i < n; ++i) {
        d[i][i] = 0;
        for (auto e : g[i]) {
            d[i][e.to] = std::min(d[i][e.to], 1LL * e.cost);
            assert(std::any_of(rev[e.to].begin(), rev[e.to].end(), [&](auto a) {
                return a.to == i && a.id == e.id && a.cost == e.cost;
            }));
        }
    }
    for (int k = 0; k < n; ++k)
        for (int i = 0; i < n; ++i)
            for (int j = 0; j < n; ++j)
                if (d[i][k] != hole && d[k][j] != hole)
                    d[i][j] = std::min(d[i][j], d[i][k] + d[k][j]);
    auto all = g.warshall_floyd();
    for (int s = 0; s < n; ++s) {
        auto [dist, affected] = g.bellman_ford_with_negative_cycle(s);
        bool any = false;
        for (int v = 0; v < n; ++v) {
            bool bad = false;
            for (int k = 0; k < n; ++k)
                if (d[s][k] != hole && d[k][k] < 0 && d[k][v] != hole) bad = true;
            any |= bad;
            assert(affected[v] == bad);
            if (!bad) {
                int expected = d[s][v] == hole ? INT_MAX : static_cast<int>(d[s][v]);
                assert(dist[v] == expected && all[s][v] == expected);
            } else {
                assert(dist[v] == INT_MIN);
            }
        }
        assert(g.bellman_ford(s) == std::make_pair(dist, any));
    }
}

static void check_coloring(const G& g) {
    int n = g.size();
    auto edges = g.edges();
    auto color = g.bipartite_coloring();
    bool possible = false;
    for (int mask = 0; mask < (1 << n) && !possible; ++mask) {
        possible = true;
        for (auto e : edges)
            if ((((mask >> e.from) ^ (mask >> e.to)) & 1) == 0) possible = false;
    }
    assert(bool(color) == possible);
    if (possible)
        for (auto e : edges) assert((*color)[e.from] != (*color)[e.to]);
}

static void check_undirected(const G& g) {
    int n = g.size(), m = g.edge_count();
    auto edges = g.edges();
    auto remove = [&](int vertex, int mask) {
        UnionFind uf(n);
        for (auto e : edges)
            if (e.from != vertex && e.to != vertex && !(mask >> e.id & 1)) uf.unite(e.from, e.to);
        return uf;
    };
    auto initial = remove(-1, 0);
    int base = initial.component_count();
    assert(int(g.connected_components().size()) == base);
    check_cycle(g, false, m > n - base);
    Lowlink low(g);
    int mask = 0;
    for (int i = 0; i < m; ++i) {
        bool bridge = remove(-1, 1 << i).component_count() > base;
        if (bridge) mask |= 1 << i;
        assert(bridge == low.is_bridge(i));
    }
    auto part = remove(-1, mask);
    auto forest = low.bridge_forest();
    assert(forest.size() == part.component_count());
    assert(forest.edge_count() == __builtin_popcount(unsigned(mask)));
    assert(forest.find_cycle(false).empty());
    for (auto e : forest.edges()) {
        auto original = edges[low.bridge_ids()[e.id]];
        assert(std::minmax(e.from, e.to) ==
               std::minmax(low.component(original.from), low.component(original.to)));
    }
    Vec cuts;
    auto groups = low.two_edge_connected_components();
    assert(int(groups.size()) == low.component_count());
    for (int i = 0; i < n; ++i) {
        bool cut = remove(i, 0).component_count() - 1 > base;
        assert(low.is_articulation(i) == cut);
        if (cut) cuts.push_back(i);
        const auto& group = groups[low.component(i)];
        assert(std::find(group.begin(), group.end(), i) != group.end());
        for (int j = 0; j < n; ++j)
            assert((low.component(i) == low.component(j)) == part.same(i, j));
    }
    assert(low.articulation_points() == cuts);
    auto result = g.minimum_spanning_forest();
    assert(result.components == base && int(result.edge_ids.size()) == n - base);
    UnionFind chosen(n);
    long long sum = 0, best = LLONG_MAX;
    for (int id : result.edge_ids) {
        auto e = edges[id];
        assert(chosen.unite(e.from, e.to));
        sum += e.cost;
    }
    for (int skip = 0; skip < (1 << m); ++skip) {
        if (__builtin_popcount(unsigned(skip)) != m - (n - base)) continue;
        if (remove(-1, skip).component_count() != base) continue;
        long long cost = 0;
        for (auto e : edges)
            if (!(skip >> e.id & 1)) cost += e.cost;
        best = std::min(best, cost);
    }
    assert(sum == best && result.cost == best);
}

static void check_matching(BipartiteMatching& matching, const std::vector<Vec>& adj) {
    int n = matching.left_size(), m = matching.right_size();
    Vec dp(1 << m);
    for (int u = 0; u < n; ++u) {
        for (int mask = (1 << m) - 1; mask >= 0; --mask) {
            for (int v : adj[u]) {
                if ((mask >> v) & 1) continue;
                int to = mask | (1 << v);
                dp[to] = std::max(dp[to], dp[mask] + 1);
            }
        }
    }
    int expected = *std::max_element(dp.begin(), dp.end());
    auto [left, right] = matching.minimum_vertex_cover();
    assert(int(left.size() + right.size()) == expected);
    Vec seen_left(n), seen_right(m);
    for (int u : left) seen_left[u] = 1;
    for (int v : right) seen_right[v] = 1;
    for (int u = 0; u < n; ++u)
        for (int v : adj[u]) assert(seen_left[u] || seen_right[v]);
    auto pairs = matching.pairs();
    assert(matching.max_matching() == expected && int(pairs.size()) == expected);
    Vec l(n, -1), r(m, -1);
    for (auto [u, v] : pairs) {
        assert(std::find(adj[u].begin(), adj[u].end(), v) != adj[u].end());
        assert(l[u] == -1 && r[v] == -1);
        l[u] = v;
        r[v] = u;
    }
    assert(l == matching.left_match() && r == matching.right_match());
}

static void boundaries() {
    G empty;
    check_dag(empty);
    check_nonnegative(empty, {}, true);
    check_undirected(empty);
    assert(empty.BFS({}).first.empty() && empty.Dijkstra({}).first.empty());

    Graph<long long> huge(5);
    huge.add_directed_edge(0, 1, LLONG_MAX - 1);
    huge.add_directed_edge(1, 2, 50);
    huge.add_directed_edge(0, 2, 7);
    assert(huge.Dijkstra(0).first[2] == 7 && huge.warshall_floyd()[0][2] == 7);
    huge.add_directed_edge(3, 3, LLONG_MIN);
    huge.add_directed_edge(3, 4, -100);
    assert(!huge.bellman_ford(0).second);
    assert(huge.bellman_ford_with_negative_cycle(3).second ==
           std::vector<bool>({false, false, false, true, true}));
    assert(huge.warshall_floyd()[3][3] < 0);

    // 途中で int を超えた後に負辺で戻ってくる経路も保持する。
    G neg(4);
    neg.add_directed_edge(2, 0, 1500000000);
    neg.add_directed_edge(0, 3, 1500000000);
    neg.add_directed_edge(3, 1, -2000000000);
    assert(neg.warshall_floyd()[2][1] == 1000000000);
    neg.add_directed_edge(1, 2, -2000000000);
    auto d = neg.warshall_floyd();
    assert(d[2][2] < 0);
    Graph<long long> neg64(4);
    neg64.add_directed_edge(2, 0, LLONG_MAX - 10);
    neg64.add_directed_edge(0, 3, LLONG_MAX - 10);
    neg64.add_directed_edge(3, 1, LLONG_MIN);
    neg64.add_directed_edge(1, 2, LLONG_MIN);
    assert(neg64.warshall_floyd()[2][2] < 0);
    Graph<long long> dense(90);
    for (int i = 0; i < 90; ++i)
        for (int j = 0; j < 90; ++j) dense.add_directed_edge(i, j, LLONG_MIN);
    assert(dense.warshall_floyd()[0][0] == LLONG_MIN);

    Graph<unsigned char> narrow(257);
    for (int i = 0; i < 256; ++i) narrow.add_edge(i, i + 1);
    try { narrow.BFS(0); assert(false); }
    catch (const std::overflow_error&) {}
    try { narrow.count_shortest_paths(0); assert(false); }
    catch (const std::overflow_error&) {}
    assert(narrow.BFS01(0).first.back() == UCHAR_MAX);
    assert(narrow.Dijkstra(0).first.back() == UCHAR_MAX);

    G chain(66);
    for (int i = 1; i < chain.size(); ++i) {
        chain.add_directed_edge(i - 1, i);
        chain.add_directed_edge(i - 1, i);
    }
    try { chain.count_shortest_paths(0); assert(false); }
    catch (const std::overflow_error&) {}
    try { chain.dag_path_count(0); assert(false); }
    catch (const std::overflow_error&) {}
    assert(chain.count_shortest_paths<__int128_t>({0, 0}).second.back() == (__int128_t(1) << 65));
    assert(chain.dag_path_count<__int128_t>(0).back() == (__int128_t(1) << 65));

    G weights(3);
    weights.add_edge(0, 1, INT_MAX - 2);
    weights.add_edge(1, 2, INT_MAX - 2);
    assert(weights.minimum_spanning_forest().cost == 2LL * (INT_MAX - 2));
    G paths(4);
    paths.add_directed_edge(0, 1, 1);
    paths.add_directed_edge(2, 1, 0);
    assert(paths.BFS({0, 2}).first[1] == 1);
    assert(paths.BFS01({0, 2}).first[1] == 0);
    assert(paths.Dijkstra({0, 2}).first[1] == 0);
    assert(paths.count_shortest_paths({0, 2, 0}).second[1] == 2);
    assert(paths.BFS01(0).first[1] == 1 && paths.BFS(0).first[1] == 1);
    assert(paths.path(0, 3, paths.BFS(0).second).empty());
    assert(paths.connected_components().size() == 2);
}

static void weighted_paths() {
    // 64 bit の各桁でバケットの繰り下がりを検査する。
    Graph<unsigned long long> wide(65);
    for (int i = 0; i < 64; ++i) wide.add_directed_edge(0, i + 1, 1ULL << i);
    auto distances = wide.Dijkstra(0).first;
    for (int i = 0; i < 64; ++i) assert(distances[i + 1] == (1ULL << i));
    Graph<double> real(3);
    real.add_edge(0, 1, 0.5);
    real.add_edge(1, 2, 0.25);
    assert(real.Dijkstra(0).first[2] == 0.75);
    assert(real.warshall_floyd()[0][2] == 0.75);
    for (int it = 0; it < 80; ++it) {
        int n = 5 + random_below(25);
        Graph<long long> g(n);
        for (int i = 0; i < 6 * n; ++i) {
            long long cost = (1LL << random_below(52)) + random_below(1000000);
            g.add_directed_edge(random_below(n), random_below(n), cost);
        }
        auto d = g.warshall_floyd();
        for (int s = 0; s < n; ++s) {
            assert(g.Dijkstra(s).first == d[s]);
            assert(g.bellman_ford(s).first == d[s]);
        }
    }
}

static void deep_paths() {
    const int n = 150000;
    G line(n);
    BipartiteMatching matching(n, n);
    for (int i = 0; i + 1 < n; ++i) {
        line.add_edge(i, i + 1);
        matching.add_edge(i, i);
        matching.add_edge(i, i + 1);
    }
    matching.add_edge(n - 1, 0);
    assert(matching.max_matching() == n);
    assert(matching.minimum_vertex_cover().first.size() == n);
    Lowlink low(line);
    assert(low.component_count() == n);
    assert(int(low.articulation_points().size()) == n - 2);
    assert(line.find_cycle(false).empty());
    line.add_edge(n - 1, 0);
    assert(int(line.find_cycle(false).size()) == n);
}

int main() {
    boundaries();
    for (int it = 0; it < 1600; ++it) {
        int n = random_below(7) + 1, m = random_below(12);
        G directed(n), undirected(n), weighted(n);
        bool binary = it % 2 == 0;
        for (int i = 0; i < m; ++i) {
            int u = random_below(n), v = random_below(n), weight = random_below(15) - 5;
            directed.add_directed_edge(u, v, weight);
            undirected.add_edge(u, v, weight);
            int cost = random_below(binary ? 2 : 50);
            if (random_below(2)) weighted.add_edge(u, v, cost);
            else weighted.add_directed_edge(u, v, cost);
        }
        check_dag(directed);
        check_distances(directed);
        check_distances(undirected);
        check_coloring(weighted);
        check_coloring(undirected);
        check_undirected(undirected);
        Vec sources(random_below(n + 2));
        for (int& v : sources) v = random_below(n);
        check_nonnegative(weighted, sources, binary);
    }
    for (int mask = 0; mask < (1 << 16); ++mask) {
        BipartiteMatching matching(4, 4);
        std::vector<Vec> adj(4);
        for (int i = 0; i < 16; ++i) {
            if (!(mask >> i & 1)) continue;
            adj[i / 4].push_back(i % 4);
            matching.add_edge(i / 4, i % 4);
        }
        check_matching(matching, adj);
    }
    for (int it = 0; it < 1200; ++it) {
        int n = random_below(10), m = random_below(9);
        BipartiteMatching matching(n, m);
        std::vector<Vec> adj(n);
        check_matching(matching, adj);
        if (!n || !m) continue;
        for (int phase = 0; phase < 4; ++phase) {
            for (int last = random_below(14); last > 0; --last) {
                int u = random_below(n), v = random_below(m);
                adj[u].push_back(v);
                matching.add_edge(u, v);
            }
            check_matching(matching, adj);
        }
    }
    weighted_paths();
    deep_paths();
}
