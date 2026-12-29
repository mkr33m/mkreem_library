#include "../Graph/Graph.hpp"
#include "../Graph/Tree.hpp"
#include "../Others/FastIO.hpp"
#include <algorithm>
#include <array>
#include <cassert>
#include <climits>
#include <cstdio>
#include <limits>
#include <random>
#include <sstream>
#include <string>
#include <vector>

using G = Graph<long long>;
using Vec = std::vector<int>;

template<class F>
void stream(const std::string& input, const std::string& expected, F run) {
    auto in = std::tmpfile(), out = std::tmpfile();
    assert(in && out);
    assert(std::fwrite(input.data(), 1, input.size(), in) == input.size());
    std::rewind(in);
    {
        FastIO io(in, out);
        run(io);
        char c = '?';
        std::string s = "old";
        assert(!io.read_char(c) && c == '?' && !io.read(s) && s == "old");
    }
    std::rewind(out);
    std::string got(expected.size() + 1, '\0');
    assert(std::fread(got.data(), 1, got.size(), out) == expected.size());
    got.pop_back();
    assert(got == expected);
    std::fclose(in);
    std::fclose(out);
}

void test_io() {
    stream("1 2 0 1", "", [](FastIO& io) {
        Graph<double> g(2);
        Tree<__int128> tree(2);
        assert(g.read_undirected(io, 1) && g[1].front().cost == 1);
        assert(tree.read_directed(io, 0) && tree.get_weighted_depth(1) == 1);
    });
    for (int n : {1, 65535, 65536, 65537, 131072, 270000}) {
        const std::string x(n, 'x');
        const std::string y = "\xe7\xab\xb6\xe3\x83\x97\xe3\x83\xad";
        stream(x + " \r\n " + y + "\tAB -9 65 1 2 3 -4 +5 p q " + x,
               x + "\n" + y + " A B -9 65!\n1:2:3\n-4 5\np q\n\n" + x + "\n",
               [&](FastIO& io) {
            std::string a, b, last;
            char c, d, num;
            int k;
            int ints[3];
            std::array<int, 2> pair;
            std::vector<std::string> words(2);
            assert(io.read(a, b) && io.read_char(c) && io.read_char(d));
            assert(io.read(k, num, ints, pair, words, last));
            assert(a == x && b == y && c == 'A' && d == 'B' && k == -9 && num == 65 && last == x);
            io.write(a);
            io.writeln(b, c, d, k, "65!");
            io.write_range(ints, ':');
            io.write_range(pair);
            io.write_range(words);
            io.write_range(Vec{});
            io.write(last);
        });
    }
    stream("1 2 3 0 2 4 1 2 3 2 3 7\n1 2\n2 3\n1", "", [](FastIO& io) {
        G g(3);
        assert(g.read_weighted_directed(io, 2, 0));
        assert(g[0].size() == 1 && g[0][0].cost == 4 && g[2].empty());
        Tree<long long> t(3);
        assert(t.read_weighted_undirected(io));
        assert(t.get_weighted_depth(2) == 10 && t.get_parent(1) == 0);
        Tree<> u(3);
        assert(u.read_directed(io));
        assert(u.get_depth(2) == 2 && u[2].empty());
        assert(!g.read_undirected(io, 1));
        assert(g.edge_count() == 2);
    });
    stream("3 1 3 0", "", [](FastIO& io) {
        Tree<> one(1), partial(3);
        Tree<__int128> tree(4, 2);
        assert(one.read_parents(io) && one.get_size(0) == 1);
        assert(tree.read_parents(io, 1, true) && tree.get_parent(1) == 0);
        assert(tree[1].empty() && tree.get_weighted_depth(1) == 2);
        assert(!partial.read_parents(io, 0) && partial.edge_count() == 1);
        partial.add_edge(1, 2);
        partial.build();
        assert(partial.get_depth(2) == 2);
    });
    stream("17 -3", "17 -3 5\n\n", [](FastIO& io) {
        Vec xs(3, 5);
        assert(!io.read(xs));
        io.write_range(xs);
        io.writeln();
    });
    std::istringstream data("1 2 7 0 1 2 3 2 1");
    auto* old = std::cin.rdbuf(data.rdbuf());
    G g(3);
    int m = 1, padding = 0;
    g.read_weighted_undirected(m);
    g.read_directed(m, padding);
    g.read_undirected(m);
    g.read(m, false, true, 1);
    std::cin.rdbuf(old);
    assert(g.edge_count() == 4 && g[0][0].cost == 7 && g[2][0].to == 1);
}

// 小さな有向・無向混在グラフの単純路を列挙する。同じ最短距離なら頂点と辺を合併。
struct Answer {
    long long dist = LLONG_MAX, ways = 0;
    int vertices = 0, edges = 0;
};

std::vector<Answer> brute(const G& g, Vec starts, bool unit) {
    std::sort(starts.begin(), starts.end());
    starts.erase(std::unique(starts.begin(), starts.end()), starts.end());
    std::vector<Answer> res(g.size());
    auto dfs = [&](auto&& self, int v, long long d, int vs, int es) -> void {
        auto& best = res[v];
        if (d < best.dist) best = {d, 0, 0, 0};
        if (d == best.dist) {
            ++best.ways;
            best.vertices |= vs;
            best.edges |= es;
        }
        for (const auto& e : g[v]) {
            if ((vs >> e.to) & 1) continue;
            self(self, e.to, d + (unit ? 1 : e.cost), vs | (1 << e.to), es | (1 << e.id));
        }
    };
    for (int s : starts) dfs(dfs, s, 0, 1 << s, 0);
    return res;
}

void check_path(const Vec& starts, int t, long long d, const std::vector<G::Edge>& path, bool unit) {
    if (d == LLONG_MAX) {
        assert(path.empty());
        return;
    }
    int v = t;
    for (auto it = path.rbegin(); it != path.rend(); ++it) {
        assert(it->to == v);
        d -= unit ? 1 : it->cost;
        v = it->from;
    }
    assert(d == 0 && std::find(starts.begin(), starts.end(), v) != starts.end());
}

void check_results(const G& g, const Vec& starts, bool unit, bool binary, const std::vector<Answer>& ans) {
    auto all = [&](bool trace) {
        if (unit) return g.bfs(starts, trace);
        return binary ? g.bfs01(starts, trace) : g.dijkstra(starts, trace);
    };
    auto one = [&](int t, bool trace) {
        if (unit) return g.bfs_to(starts, t, trace);
        return binary ? g.bfs01_to(starts, t, trace) : g.dijkstra_to(starts, t, trace);
    };
    auto full = all(true), light = all(false);
    assert(light.prev.empty() && light.dist == full.dist);
    for (int t = 0; t < g.size(); ++t) {
        auto route = one(t, true), dist = one(t, false);
        long long d = ans[t].dist;
        assert(full.dist[t] == d && route.distance == d && dist.distance == d);
        assert(light.reachable(t) == (d != LLONG_MAX) && route.reachable() == light.reachable(t));
        assert(dist.path.empty());
        check_path(starts, t, d, full.path_to(t), unit);
        check_path(starts, t, d, route.path, unit);
    }
}

void test_graph() {
    std::mt19937 rng(78787);
    for (int trial = 0; trial < 1500; ++trial) {
        int n = 1 + rng() % 7, m = rng() % 14;
        G g(n);
        bool binary = trial % 2;
        for (int j = 0; j < m; ++j) {
            int u = rng() % n, v = rng() % n, w = binary ? rng() % 2 : 1 + rng() % 8;
            if (rng() % 2) g.add_edge(u, v, w);
            else g.add_directed_edge(u, v, w);
        }
        Vec starts(rng() % 5);
        for (int& s : starts) s = rng() % n;
        auto ans = brute(g, starts, false);
        check_results(g, starts, true, false, brute(g, starts, true));
        check_results(g, starts, false, false, ans);
        if (binary) {
            check_results(g, starts, false, true, ans);
            continue;
        }
        auto [dist, ways] = g.count_weighted_shortest_paths(starts);
        int vertices = 0, edges = 0;
        for (int v = 0; v < n; ++v) {
            assert(ans[v].dist == dist[v] && ans[v].ways == ways[v]);
            vertices |= ans[v].vertices;
            edges |= ans[v].edges;
        }
        for (int target = -1; target < n; ++target) {
            auto dag = g.shortest_path_dag(starts, target);
            int vs = 0, es = 0;
            for (int v : dag.vertices) {
                assert(!(vs & (1 << v)));
                vs |= 1 << v;
                for (auto e : dag.out[v]) {
                    assert(e.from == v && !(vs & (1 << e.to)));
                    assert(dag.contains(e.to) && dist[e.to] == dist[v] + e.cost);
                    es |= 1 << e.id;
                }
            }
            assert(vs == (target < 0 ? vertices : ans[target].vertices));
            assert(es == (target < 0 ? edges : ans[target].edges));
            for (int v = 0; v < n; ++v) {
                assert(dag.contains(v) == ((vs >> v) & 1));
                if (dag.contains(v)) assert(dag.dist[v] == dist[v]);
                else assert(dag.out[v].empty());
            }
        }
    }
}

void test_limits() {
    G g(4);
    g.add_edge(0, 1, LLONG_MAX - 1);
    g.add_edge(1, 2, 2);
    g.add_directed_edge(0, 3, LLONG_MAX);
    assert(g.dijkstra_to({0, 0}, 1).distance == LLONG_MAX - 1);
    assert(!g.dijkstra_to(0, 2).reachable());
    assert(!g.dijkstra(0).reachable(3));
    assert(g.shortest_path_dag({0, 0}, 2).vertices.empty());
    assert(g.count_weighted_shortest_paths({0, 0}).second == (std::vector<long long>{1, 1, 0, 0}));
    assert(G(0).shortest_path_dag({}).vertices.empty());
    try { g.bfs(0, false).path_to(0); assert(false); } catch (const std::logic_error&) {}
    g.add_directed_edge(0, 0, 0);
    try { g.count_weighted_shortest_paths(0); assert(false); } catch (const std::invalid_argument&) {}
    try { g.shortest_path_dag(0); assert(false); } catch (const std::invalid_argument&) {}
    G pairs(65);
    for (int i = 0; i < 64; ++i) {
        pairs.add_directed_edge(i, i + 1);
        pairs.add_directed_edge(i, i + 1);
    }
    try { pairs.count_weighted_shortest_paths(0); assert(false); } catch (const std::overflow_error&) {}
    Graph<double> real(3);
    real.add_directed_edge(0, 1, 0.5);
    assert(real.dijkstra_to(0, 1).distance == 0.5);
}

int main() {
    test_io();
    test_graph();
    test_limits();
}
