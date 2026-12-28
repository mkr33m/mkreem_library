#include "Graph/MinCostFlow.hpp"
#include "Graph/MinCostBFlow.hpp"
#include <atcoder/mincostflow.hpp>
#include <algorithm>
#include <cassert>
#include <limits>
#include <random>
#include <stdexcept>
#include <utility>
#include <vector>

namespace {
using ll = long long;
using Point = std::pair<ll, ll>;
using Curve = std::vector<Point>;
constexpr int inf = 1000000000;
std::mt19937 rng(1234567);
int rnd(int n) { return int(rng() % n); }

struct Arc {
    int u, v, lo, hi, cost;
};

// 各辺の流量を独立に列挙し、頂点ごとの供給量と総費用を計算する。
template<class F>
void enumerate(int n, const std::vector<Arc>& arcs, F visit) {
    std::vector<int> b(n);
    auto dfs = [&](auto&& self, int i, int cost) -> void {
        if (i == int(arcs.size())) {
            visit(b, cost);
            return;
        }
        const auto& e = arcs[i];
        for (int f = e.lo; f <= e.hi; ++f) {
            b[e.u] += f;
            b[e.v] -= f;
            self(self, i + 1, cost + e.cost * f);
            b[e.u] -= f;
            b[e.v] += f;
        }
    };
    dfs(dfs, 0, 0);
}

void check_st() {
    int n = 2 + rnd(5), m = rnd(9), s = rnd(n), t = (s + 1 + rnd(n - 1)) % n;
    MinCostFlow<> g(n);
    g.reserve(m);
    std::vector<int> p(n);
    for (int& x : p) x = rnd(15);
    std::vector<Arc> arcs;
    for (int i = 0; i < m; ++i) {
        int u = rnd(n), v = rnd(n), cap = rnd(3);
        // 閉路上では p の差が相殺されるため、負辺があっても負閉路はない。
        int cost = rnd(4) + p[v] - p[u];
        assert(g.add_edge(u, v, cap, cost) == i);
        arcs.push_back({u, v, 0, cap, cost});
    }
    assert(g.size() == n && g.edge_count() == m);
    std::vector<int> best(2 * m + 1, inf);
    enumerate(n, arcs, [&](const std::vector<int>& b, int cost) {
        for (int v = 0; v < n; ++v) if (v != s && v != t && b[v]) return;
        if (b[s] >= 0) best[b[s]] = std::min(best[b[s]], cost);
    });
    assert(best[0] == 0);
    int mx = int(std::find(best.begin(), best.end(), inf) - best.begin()) - 1;
    auto curve = [&](int left, int right) {
        Curve ans{{0, 0}};
        for (int k = left + 1; k <= right; ++k) {
            if (k == right || best[k] - best[k - 1] != best[k + 1] - best[k]) {
                ans.emplace_back(k - left, best[k] - best[left]);
            }
        }
        return ans;
    };
    auto check = [&](int sent) {
        auto edges = g.edges();
        assert(int(edges.size()) == m);
        std::vector<ll> b(n);
        ll cost = 0;
        for (int i = 0; i < m; ++i) {
            MinCostFlow<>::edge e = g.get_edge(i);
            const Arc& a = arcs[i];
            assert(e.from == a.u && e.to == a.v && e.cap == a.hi && e.cost == a.cost);
            assert(0 <= e.flow && e.flow <= e.cap && e.flow == edges[i].flow);
            b[e.from] += e.flow;
            b[e.to] -= e.flow;
            cost += e.flow * e.cost;
        }
        b[s] -= sent;
        b[t] += sent;
        assert(b == std::vector<ll>(n) && cost == best[sent]);
    };
    int limit = rnd(mx + 2), mid = std::min(limit, mx);
    assert(g.flow(s, t, limit) == Point(mid, best[mid]));
    check(mid);
    assert(g.slope(s, t) == curve(mid, mx));
    check(mx);
    assert(g.flow(s, t) == Point(0, 0));
    g.reset();
    for (auto e : g.edges()) assert(e.flow == 0);
    assert(g.slope(s, t, limit) == curve(0, mid));
    assert(g.flow(s, t) == Point(mx - mid, best[mx] - best[mid]));
    check(mx);
    g.reset();
    assert(g.slope(s, t) == curve(0, mx));
}

// 大きめの非負コストのグラフ。最適解が複数あるため辺ごとの一致は要求しない。
template<class Cap, class Cost>
void check_acl() {
    int n = 2 + rnd(45), m = rnd(n * n + 1);
    MinCostFlow<Cap, Cost> g(n);
    atcoder::mcf_graph<Cap, Cost> ref(n);
    int range = rnd(2) ? 4 : 10000;
    for (int i = 0; i < m; ++i) {
        int u = rnd(n), v = rnd(n), cap = rnd(8), cost = rnd(range);
        assert(g.add_edge(u, v, cap, cost) == ref.add_edge(u, v, cap, cost));
    }
    Cap limit = rnd(200);
    auto expected = ref.slope(0, n - 1, limit);
    assert(g.slope(0, n - 1, limit) == expected);
    g.reset();
    assert(g.flow(0, n - 1, limit) == expected.back());
}

// 疎グラフで負辺、同率最短路、到達不能、距離の 128 bit 計算を確認する。
void check_sparse(int n, int degree, int range, ll scale, bool disconnected = false) {
    int s = 0, t = n - 1;
    MinCostFlow<> g(n);
    g.reserve(n * degree);
    atcoder::mcf_graph<ll, ll> ref(n);
    std::vector<ll> p(n);
    for (ll& x : p) x = (rnd(7) - 3) * scale;
    p[s] = 0;
    p[t] = scale ? -37 : 0;
    for (int i = 0; i < n * degree; ++i) {
        int u = i % n;
        int l = disconnected && u >= n / 2 ? n / 2 : 0;
        int r = disconnected && u < n / 2 ? n / 2 : n;
        int v = i < n ? (u + 1 == r ? l : u + 1) : l + rnd(r - l);
        int cap = i < n ? 3 : rnd(4), cost = rnd(range);
        g.add_edge(u, v, cap, cost + p[v] - p[u]);
        ref.add_edge(u, v, cap, cost);
    }
    // 頂点ごとの費用差は経路の両端だけが残り、折れ点の流量は変わらない。
    auto expected = ref.slope(s, t, 24);
    for (auto& [f, c] : expected) c += f * (p[t] - p[s]);
    assert(g.slope(s, t, 24) == expected);
    std::vector<ll> balance(n);
    __int128 total = 0;
    for (auto e : g.edges()) {
        assert(0 <= e.flow && e.flow <= e.cap);
        balance[e.from] += e.flow;
        balance[e.to] -= e.flow;
        total += __int128(e.flow) * e.cost;
    }
    balance[s] -= expected.back().first;
    balance[t] += expected.back().first;
    assert(balance == std::vector<ll>(n) && total == expected.back().second);
}

void check_b_flow() {
    int n = 1 + rnd(6), m = rnd(9);
    MinCostBFlow<> g(n);
    g.reserve(m);
    std::vector<Arc> arcs;
    std::vector<int> demand(n);
    for (int i = 0; i < m; ++i) {
        int u = rnd(n), v = rnd(n), lo = rnd(5) - 2, hi = lo + rnd(3), c = rnd(11) - 5;
        assert(g.add_edge(u, v, lo, hi, c) == i);
        arcs.push_back({u, v, lo, hi, c});
        int f = lo + rnd(hi - lo + 1);
        demand[u] -= f;
        demand[v] += f;
    }
    assert(g.size() == n && g.edge_count() == m);
    if (rnd(2)) {
        ++demand[rnd(n)];
        --demand[rnd(n)];
    }
    for (int i = 0; i < n; ++i) {
        if (demand[i] > 0) g.add_demand(i, demand[i]);
        else g.add_supply(i, -demand[i]);
    }
    int best = inf;
    enumerate(n, arcs, [&](const std::vector<int>& b, int cost) {
        for (int i = 0; i < n; ++i) if (b[i] != -demand[i]) return;
        best = std::min(best, cost);
    });
    assert(g.solve() == (best != inf));
    if (best == inf) return;
    assert(g.cost() == best);
    auto edges = g.edges();
    assert(int(edges.size()) == m);
    ll cost = 0;
    for (int i = 0; i < m; ++i) {
        auto e = g.get_edge(i);
        const Arc& a = arcs[i];
        assert(e.from == a.u && e.to == a.v && e.lower == a.lo && e.upper == a.hi && e.cost == a.cost);
        assert(e.flow == edges[i].flow && a.lo <= e.flow && e.flow <= a.hi);
        demand[a.u] += e.flow;
        demand[a.v] -= e.flow;
        cost += e.cost * e.flow;
        ll reduced = e.cost + g.potential(a.u) - g.potential(a.v);
        if (e.flow < a.hi) assert(reduced >= 0);
        if (e.flow > a.lo) assert(reduced <= 0);
    }
    assert(demand == std::vector<int>(n) && cost == best);
}

// 単位容量で退化が頻発する場合と、複数の木辺の向きを反転して付け替える場合。
void check_b_flow_pivots() {
    constexpr int n = 32;
    for (bool unit : {true, false}) {
        MinCostBFlow<> g(2 * n);
        const int amount = unit ? 3 : 21;
        for (int i = 0; i < n; ++i) {
            g.add_supply(i, amount);
            g.add_demand(n + i, amount);
            for (int j = 0; j < n; ++j) {
                int cap = unit ? 1 : 1 + (i + j) % 7;
                int cost = (17 * i + 13 * j + 3 * i * j) % (unit ? 4 : 97);
                g.add_edge(i, n + j, 0, cap, cost);
            }
        }
        assert(g.solve());
        std::vector<ll> balance(2 * n);
        ll total = 0;
        for (auto e : g.edges()) {
            assert(e.lower <= e.flow && e.flow <= e.upper);
            balance[e.from] += e.flow;
            balance[e.to] -= e.flow;
            total += e.flow * e.cost;
            ll reduced = e.cost + g.potential(e.from) - g.potential(e.to);
            if (e.flow < e.upper) assert(reduced >= 0);
            if (e.flow > e.lower) assert(reduced <= 0);
        }
        for (int i = 0; i < n; ++i) assert(balance[i] == amount && balance[n + i] == -amount);
        assert(total == g.cost());
    }
}

template<class F>
void check_overflow(MinCostFlow<>& g, F op) {
    auto before = g.edges();
    try {
        op();
        assert(false);
    } catch (const std::overflow_error&) {}
    for (int i = 0; i < g.edge_count(); ++i) assert(g.get_edge(i).flow == before[i].flow);
}

void check_cost_limits() {
    constexpr ll lo = std::numeric_limits<ll>::min(), hi = std::numeric_limits<ll>::max();
    MinCostFlow<> g(2);
    g.add_edge(0, 1, 3, lo);
    assert(g.slope(0, 1, 1) == Curve({{0, 0}, {1, lo}}));
    check_overflow(g, [&] { g.flow(0, 1); });
    check_overflow(g, [&] { g.slope(0, 1); });
    // 折れ点の費用は範囲外でも、最終的な費用は表現できる。
    g.add_edge(0, 1, 2, hi);
    check_overflow(g, [&] { g.slope(0, 1); });
    assert(g.flow(0, 1) == Point(4, -2));

    MinCostFlow<> h(2);
    h.add_edge(0, 1, 1, 1);
    h.add_edge(0, 1, 1, hi);
    check_overflow(h, [&] { h.flow(0, 1); });
    check_overflow(h, [&] { h.slope(0, 1); });

    MinCostFlow<> path(17);
    for (int i = 0; i < 16; ++i) path.add_edge(i, i + 1, 1LL << 62, 1LL << 62);
    // 総費用はちょうど 2^128。
    check_overflow(path, [&] { path.flow(0, 16); });
    check_overflow(path, [&] { path.slope(0, 16); });
}

void check_boundaries() {
    MinCostFlow<> empty;
    assert(empty.size() == 0 && empty.edges().empty());
    MinCostFlow<> g(6);
    for (int i = 0; i < 2; ++i) {
        g.add_edge(4, i, 1, 0);
        g.add_edge(i + 2, 5, 1, 0);
    }
    int id = g.add_edge(0, 2, 1, -1);
    g.add_edge(0, 3, 1, 3);
    g.add_edge(1, 2, 1, 4);
    g.add_edge(1, 3, 1, 100);
    assert(g.flow(4, 5, 0) == Point(0, 0));
    assert(g.flow(4, 5, 1) == Point(1, -1) && g.get_edge(id).flow == 1);
    // 2 単位目で最初の割り当てを取り消す。
    assert(g.flow(4, 5) == Point(1, 8) && g.get_edge(id).flow == 0);
    g.add_edge(4, 5, 2, 9);
    assert(g.slope(4, 5) == Curve({{0, 0}, {2, 18}}));

    MinCostFlow<> cycle(4);
    cycle.add_edge(0, 1, 1, 0);
    cycle.add_edge(2, 3, 1, -4);
    cycle.add_edge(3, 2, 1, 3);
    try {
        (void)cycle.flow(0, 1);
        assert(false);
    } catch (const std::invalid_argument&) {}

    MinCostFlow<> parallel(2);
    parallel.add_edge(0, 0, 2, 0);
    parallel.add_edge(0, 1, 0, -10);
    for (int i = 0; i < 1024; ++i) parallel.add_edge(0, 1, 1, i % 2);
    assert(parallel.slope(0, 1, 520) == Curve({{0, 0}, {512, 0}, {520, 8}}));
    assert(parallel.slope(0, 1) == Curve({{0, 0}, {504, 504}}));

    MinCostFlow<> wide(2);
    constexpr ll hi = std::numeric_limits<ll>::max();
    wide.add_edge(0, 1, hi, 1);
    assert(wide.flow(0, 1) == Point(hi, hi));
    MinCostFlow<ll, int> mixed(2);
    mixed.add_edge(0, 1, hi - 1, 0);
    mixed.add_edge(0, 1, 1, 42);
    assert(mixed.flow(0, 1) == std::make_pair(hi, 42));
    MinCostFlow<> expensive(4);
    constexpr ll w = 2000000000000000000LL;
    for (int i = 0; i < 3; ++i) expensive.add_edge(i, i + 1, 1, w);
    assert(expensive.flow(0, 3) == Point(1, 3 * w));
    MinCostFlow<int, int> big(2);
    big.add_edge(0, 1, 2, 1000000000);
    assert(big.flow(0, 1) == std::make_pair(2, 2000000000));

    constexpr int n = 100000;
    MinCostFlow<> path(n);
    path.reserve(n - 1);
    for (int i = 1; i < n; ++i) path.add_edge(i - 1, i, 2, 0);
    assert(path.flow(0, n - 1) == Point(2, 0));

    // 頂点番号と逆向きの長い負辺列。容量 0 の辺を除けば DAG。
    MinCostFlow<> reverse_path(n);
    reverse_path.reserve(n + 3);
    for (int i = 2; i < n; ++i) reverse_path.add_edge(i, i - 1, 3, -1);
    for (int i = 0; i < 3; ++i) reverse_path.add_edge(1, 0, 1, -1);
    reverse_path.add_edge(0, n - 1, 0, 0);
    assert(reverse_path.slope(n - 1, 0) == Curve({{0, 0}, {3, -3 * (n - 1)}}));

    MinCostBFlow<> none(0);
    assert(none.solve() && none.cost() == 0);
    MinCostBFlow<> b(3);
    b.add_supply(0, 2);
    assert(!b.solve());
    b.add_demand(1, 2);
    assert(!b.solve());
    b.add_edge(1, 0, -3, -1, 4);
    assert(b.solve() && b.cost() == -8 && b.get_edge(0).flow == -2);
    // 供給点とつながらない成分の負閉路。最小費用は 64 bit に収まらない。
    constexpr ll k = 1000000000;
    for (int i = 0; i < 32; ++i) b.add_edge(2, 2, -k, k, -k);
    assert(b.solve() && b.cost() == -8 - __int128(32) * k * k);

    MinCostBFlow<> overflow(1);
    for (int i = 0; i < 3; ++i) overflow.add_edge(0, 0, hi, hi, hi);
    try {
        (void)overflow.solve();
        assert(false);
    } catch (const std::overflow_error&) {}

    // 上限と下限の差、下限処理後の供給量の両方が Cap を超える。
    MinCostBFlow<> huge(2);
    huge.add_edge(0, 1, std::numeric_limits<ll>::min(), hi, 1);
    huge.add_supply(0, 1);
    huge.add_demand(1, 1);
    assert(huge.solve() && huge.cost() == 1 && huge.get_edge(0).flow == 1);
}
} // namespace

int main() {
    check_boundaries();
    check_cost_limits();
    check_b_flow_pivots();
    for (int i = 0; i < 5000; ++i) {
        check_st();
        check_b_flow();
    }
    for (int i = 0; i < 100; ++i) {
        check_acl<int, int>();
        check_acl<ll, int>();
        check_acl<int, ll>();
        check_acl<ll, ll>();
    }
    for (int n : {530, 777, 1100}) {
        check_sparse(n, 3, 1000000, 0);
        check_sparse(n, 4, 2, 100);
        check_sparse(n, 6, 1000000, 1LL << 60);
        check_sparse(n, 8, 1000000, 100, true);
        check_sparse(n, 12, 1, 0);
        check_sparse(n, 20, 1000000, 1000000);
    }
}
