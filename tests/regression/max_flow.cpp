#include "../../Graph/MaxFlow.hpp"

#include <algorithm>
#include <cassert>
#include <limits>
#include <random>
#include <utility>
#include <vector>

namespace {
using std::vector;
struct Arc { int u, v, cap; };

int brute(int n, int s, int t, const vector<Arc>& arcs) {
    int best = std::numeric_limits<int>::max();
    for (int mask = 0; mask < (1 << n); ++mask) {
        if (!(mask >> s & 1) || (mask >> t & 1)) continue;
        int cut = 0;
        for (auto [u, v, cap] : arcs) {
            if ((mask >> u & 1) && !(mask >> v & 1)) cut += cap;
        }
        best = std::min(best, cut);
    }
    return best;
}

void check(MaxFlow<int>& g, int s, int t, const vector<Arc>& arcs, int value, int optimum) {
    const auto es = g.edges();
    assert(es.size() == arcs.size() && g.edge_count() == int(arcs.size()));
    vector<int> net(g.size());
    for (int i = 0; i < g.edge_count(); ++i) {
        const MaxFlow<int>::edge e = g.get_edge(i);
        const auto [u, v, cap, f] = es[i];
        assert(u == arcs[i].u && v == arcs[i].v && cap == arcs[i].cap);
        assert(e.from == u && e.to == v && e.cap == cap && e.flow == f);
        assert(0 <= f && f <= cap);
        net[u] += f;
        net[v] -= f;
    }
    net[s] -= value;
    net[t] += value;
    assert(net == vector<int>(g.size()));

    // 上限で中断した場合も、返ったフローから残余グラフを復元して照合する。
    vector<bool> seen(g.size());
    seen[s] = true;
    for (int i = 1; i < g.size(); ++i) {
        for (auto [u, v, cap, f] : es) {
            if (seen[u] && f < cap) seen[v] = true;
            if (seen[v] && f > 0) seen[u] = true;
        }
    }
    assert(g.min_cut(s) == seen && seen[t] == (value < optimum));
    if (seen[t]) return;
    int cut = 0;
    vector<int> ids;
    for (int i = 0; i < g.edge_count(); ++i) {
        auto [u, v, cap] = arcs[i];
        if (seen[u] && !seen[v] && cap > 0) {
            cut += cap;
            ids.push_back(i);
        }
    }
    assert(cut == optimum && g.cut_edges(s) == ids);
}

void randomized() {
    std::mt19937 rng(982131);
    for (int trial = 0; trial < 2000; ++trial) {
        int n = 2 + rng() % 7, s = rng() % n, t = (s + 1 + rng() % (n - 1)) % n;
        MaxFlow<int> g(n);
        assert(g.size() == n);
        vector<Arc> arcs;
        auto add = [&] {
            int u = rng() % n, v = rng() % n, cap = rng() % 10;
            int id = g.add_edge(u, v, cap);
            assert(id == int(arcs.size()));
            arcs.push_back({u, v, cap});
        };
        for (int m = rng() % 45; m > 0; --m) add();
        int opt = brute(n, s, t, arcs), limit = rng() % 13;
        int val = g.flow(s, t, limit);
        assert(val == std::min(opt, limit));
        check(g, s, t, arcs, val, opt);
        int rest = g.flow(s, t);
        assert(val + rest == opt && g.flow(s, t) == 0);
        check(g, s, t, arcs, opt, opt);

        // フローを保ったまま容量を増減し、辺も追加して再開する。
        if (!arcs.empty()) {
            int i = rng() % arcs.size(), f = g.get_edge(i).flow;
            arcs[i].cap = f + rng() % 10;
            g.change_edge(i, arcs[i].cap, f);
        }
        add();
        int next = brute(n, s, t, arcs);
        assert(g.flow(s, t) == next - opt);
        check(g, s, t, arcs, next, next);
        g.reset();
        for (auto e : g.edges()) assert(e.flow == 0);
        int rev = brute(n, t, s, arcs);
        assert(g.flow(t, s) == rev);
        check(g, t, s, arcs, rev, rev);
    }
}

// 両端だけ単位容量の網。中央には左右をまたがない辺や中継頂点も含める。
void unit_terminals() {
    std::mt19937 rng(17421);
    constexpr int k = 12, s = 2 * k + 1, t = s + 1;
    for (int trial = 0; trial < 1000; ++trial) {
        MaxFlow<int> g(t + 1);
        vector<Arc> arcs;
        auto add = [&](int u, int v, int c) {
            g.add_edge(u, v, c);
            arcs.push_back({u, v, c});
        };
        for (int i = 0; i < k; ++i) {
            add(s, i, 1);
            add(i + k, t, 1);
        }
        for (int i = 0; i < 24; ++i) add(rng() % k, k + rng() % k, rng() % 4);
        for (int i = 0; i < 32; ++i) add(rng() % s, rng() % s, rng() % 4);
        const int limit = trial % (k + 1);
        int a = g.flow(s, t, limit);
        auto partial = g;
        int b = g.flow(s, t);
        int opt = a + b;
        // 容量、保存則、カットとの一致で最適性を検証する。
        assert(a == std::min(opt, limit));
        check(partial, s, t, arcs, a, opt);
        check(g, s, t, arcs, opt, opt);
        g.reset();
        assert(g.flow(s, t) == opt);
        check(g, s, t, arcs, opt, opt);
    }
}

// 頂点番号と辺順に依存せず、二部グラフでの解を元の辺番号で復元できること。
void bipartite() {
    std::mt19937 rng(71823);
    constexpr int k = 32;
    for (int limit = 0; limit <= k + 1; ++limit) {
        int l = k + (limit % 3 == 1), r = k + (limit % 3 == 2), n = l + r + 2;
        vector<int> id(n);
        for (int i = 0; i < n; ++i) id[i] = i;
        std::shuffle(id.begin(), id.end(), rng);
        int s = id[n - 2], t = id[n - 1], u = id[k - 1], v = id[l + k - 1];
        vector<Arc> arcs;
        for (int i = 0; i < l; ++i) arcs.push_back({s, id[i], 1});
        for (int i = 0; i < r; ++i) arcs.push_back({id[l + i], t, 1});
        // 左右とも先頭 k-1 点だけを結び、対角辺で全てマッチできるようにする。
        for (int i = 0; i < k - 1; ++i) {
            arcs.push_back({id[i], id[l + i], 1});
            arcs.push_back({id[i], id[l + rng() % (k - 1)], 1 + limit});
        }
        arcs.push_back({id[0], id[l], 7});
        std::shuffle(arcs.begin(), arcs.end(), rng);
        auto fresh = [&] {
            MaxFlow<int> g(n);
            for (auto [a, b, c] : arcs) g.add_edge(a, b, c);
            return g;
        };
        auto g = fresh();
        int a = g.flow(s, t, limit);
        assert(a == std::min(limit, k - 1));
        auto partial = g;
        assert(g.flow(s, t) == k - 1 - a);
        auto done = g;
        check(partial, s, t, arcs, a, k - 1);
        check(done, s, t, arcs, k - 1, k - 1);

        // カットを求める前に孤立点同士を結んで再開する。新規構築でも同じ値になる。
        arcs.push_back({u, v, 1});
        g.add_edge(u, v);
        assert(g.flow(s, t) == 1);
        check(g, s, t, arcs, k, k);
        auto full = fresh();
        assert(full.flow(s, t) == k);
        check(full, s, t, arcs, k, k);

        // まだ探索していなくても、change_edge で与えた初期流は二重に数えない。
        auto preset = fresh();
        for (int i = 0; i < preset.edge_count(); ++i) {
            auto e = preset.get_edge(i);
            if (e.to == u || e.from == u || e.from == v) preset.change_edge(i, 1, 1);
        }
        assert(preset.flow(s, t) == k - 1);
        check(preset, s, t, arcs, k, k);

        // 最後の 1 辺だけで左右の頂点集合が重なる。長さ 2 の増加路を見落とさない。
        arcs.back() = {u, t, 1};
        auto mixed = fresh();
        assert(mixed.flow(s, t) == k);
        check(mixed, s, t, arcs, k, k);
    }
}

template<class Cap = int>
void check_matching(int l, int r, const vector<std::pair<int, int>>& edges, int optimum) {
    const vector<int> mate = MaxFlow<Cap>::bipartite_matching(l, r, edges);
    assert(int(mate.size()) == l);
    vector<bool> valid(l), used(r);
    for (auto [u, v] : edges) if (mate[u] == v) valid[u] = true;
    int count = 0;
    for (int u = 0; u < l; ++u) {
        if (mate[u] == -1) continue;
        assert(valid[u] && !used[mate[u]]);
        used[mate[u]] = true;
        ++count;
    }
    assert(count == optimum);
}

void matching_core() {
    // 左 2 点を次数 2 の右 1 点で結ぶ。縮約後は最小次数 3 以上で、
    // 左右の点数が (19,18), (18,19) の 2 成分。密な場合と左右反転も試す。
    constexpr int k = 37, s = 4 * k, t = s + 1;
    for (int d : {3, 18}) for (bool flip : {false, true}) {
        vector<Arc> arcs;
        vector<std::pair<int, int>> edges;
        auto link = [&](int u, int v) {
            if (flip) std::swap(u, v);
            arcs.push_back({u, 2 * k + v, 1});
            edges.emplace_back(u, v);
        };
        for (int i = 0; i < 2 * k; ++i) {
            link(i, i / 2);
            int base = i / 2 < 19 ? 0 : 18;
            for (int j = 0; j < d; ++j)
                link(i, k + base + (i / 2 - base + j) % (base ? 19 : 18));
            arcs.push_back({s, i, 1});
            arcs.push_back({2 * k + i, t, 1});
        }
        link(0, k);  // 平行辺
        check_matching(2 * k, 2 * k, edges, 2 * k - 1);
        MaxFlow<int> g(t + 1);
        for (auto [u, v, c] : arcs) g.add_edge(u, v, c);
        for (int limit : {k - 1, k + 1, 2 * k}) {
            g.reset();
            int f = g.flow(s, t, limit);
            assert(f == std::min(limit, 2 * k - 1));
            auto copy = g;
            check(copy, s, t, arcs, f, 2 * k - 1);
        }
        link(36, k + 18);  // 不足する 1 組を成分間の辺で補う
        check_matching(2 * k, 2 * k, edges, 2 * k);
        g.add_edge(arcs.back().u, arcs.back().v);
        assert(g.flow(s, t) == 1);
        check(g, s, t, arcs, 2 * k, 2 * k);
    }
}

void matching_boundaries() {
    // 縮約も次数 1 の処理も起きず、貪欲に組を作った後に長さ 5 の増加路が必要になる。
    check_matching(3, 3, {{0, 1}, {0, 1}, {0, 0}, {1, 2}, {1, 2}, {1, 2},
                          {1, 1}, {2, 0}, {2, 0}, {2, 0}}, 3);
    check_matching(0, 0, {}, 0);
    check_matching(0, 10, {}, 0);
    check_matching(10, 0, {}, 0);
    check_matching(1, 10000, {{0, 9999}, {0, 9999}}, 1);
    check_matching(10000, 1, {{9999, 0}, {0, 0}}, 1);
    // マッチングの大きさと頂点番号は容量型の最大値に制限されない。
    vector<std::pair<int, int>> edges;
    for (int i = 0; i < 300; ++i) edges.emplace_back(i, 300 - i);
    check_matching<unsigned char>(301, 301, edges, 300);
}

void alternating_path() {
    constexpr int k = 128, s = 2 * k, t = s + 1;
    MaxFlow<int> g(t + 1);
    for (int i = 0; i < k; ++i) {
        g.add_edge(s, i);
        g.add_edge(k + i, t);
        if (i + 1 < k) g.add_edge(i, k + i);
    }
    assert(g.flow(s, t, k - 1) == k - 1);
    // 追加後の増加路は既存の k-1 組を全て取り消す 1 本だけ。
    int first = g.edge_count();
    for (int i = 0; i < k; ++i) g.add_edge((i + 1) % k, k + i);
    assert(g.flow(s, t) == 1);
    for (int i = 0; i < k; ++i) assert(g.get_edge(first + i).flow == 1);
}

template<class Cap>
void limits() {
    const Cap hi = std::numeric_limits<Cap>::max();
    MaxFlow<Cap> g(2);
    auto ids = g.add_undirected_edge(0, 1, hi);
    assert(ids == std::make_pair(0, 1));
    g.add_edge(0, 1, 1);
    assert(g.flow(0, 1, 0) == 0 && g.flow(0, 1) == hi);
    assert(g.min_cut(0)[1] && g.flow(0, 1) == 1);
    assert(g.get_edge(0).flow == hi && g.get_edge(1).flow == 0);
    g.reset();
    assert(g.flow(1, 0) == hi && g.get_edge(1).flow == hi);
}
} // namespace

int main() {
    MaxFlow<> empty;
    empty.reset();
    assert(empty.size() == 0 && empty.edges().empty());
    MaxFlow<> single(1);
    single.add_edge(0, 0, 4);
    single.change_edge(0, 5, 3);
    assert(single.get_edge(0).cap == 5 && single.get_edge(0).flow == 3);
    assert(single.min_cut(0) == vector<bool>{true} && single.cut_edges(0).empty());
    single.add_undirected_edge(0, 0);
    single.min_cut(0);
    assert(single.get_edge(0).flow == 3 && single.get_edge(2).cap == 1);
    randomized();
    unit_terminals();
    bipartite();
    matching_core();
    matching_boundaries();
    alternating_path();
    limits<long long>();
    limits<unsigned long long>();

    // 既存の 0→1→2→3 に対し、1→2 を取り消して初めて増流できる。
    MaxFlow<> g(4);
    for (int i = 0; i < 3; ++i) {
        g.add_edge(i, i + 1, 1);
        g.change_edge(i, 1, 1);
    }
    g.add_edge(0, 2);
    g.add_edge(1, 3);
    assert(g.flow(0, 3) == 1 && g.get_edge(1).flow == 0);

    constexpr int n = 300000;
    MaxFlow<int> path(n);
    path.reserve(n - 1);
    for (int i = 1; i < n; ++i) path.add_edge(i - 1, i, 3);
    assert(path.flow(0, n - 1, 2) == 2 && path.flow(0, n - 1) == 1);
    assert(path.cut_edges(0) == vector<int>{0});
}
