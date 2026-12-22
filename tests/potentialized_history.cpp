#include "../DataStructure/PartiallyPersistentPotentializedUnionFind.hpp"
#include "../DataStructure/RollbackPotentializedUnionFind.hpp"
#include <algorithm>
#include <array>
#include <cstdlib>
#include <iostream>
#include <optional>
#include <queue>
#include <random>
#include <utility>
#include <vector>

namespace {
using Result = PotentialMergeResult;
using P = std::array<int, 4>;
using Opt = std::optional<P>;
using Graph = std::vector<std::vector<std::pair<int, P>>>;

void check(bool ok) {
    if (!ok) std::abort();
}

struct Permutation {
    using S = P;
    static P e() { return {0, 1, 2, 3}; }
    static P op(const P& a, const P& b) {
        P c;
        for (int i = 0; i < 4; ++i) c[i] = a[b[i]];
        return c;
    }
    static P inv(const P& a) {
        P b;
        for (int i = 0; i < 4; ++i) b[a[i]] = i;
        return b;
    }
};

// 制約グラフを始点 s から辿り、p(s)^{-1}p(v) を直接計算する。
std::vector<Opt> bfs(const Graph& graph, int s) {
    std::vector<Opt> w(graph.size());
    std::queue<int> q;
    w[s] = Permutation::e();
    q.push(s);
    while (!q.empty()) {
        int v = q.front();
        q.pop();
        for (const auto& [u, delta] : graph[v]) {
            if (w[u]) continue;
            w[u] = Permutation::op(*w[v], delta);
            q.push(u);
        }
    }
    return w;
}

template <class UF>
void update(UF& uf, Graph& g, std::mt19937& rng) {
    int u = int(rng() % g.size()), v = int(rng() % g.size());
    auto old = bfs(g, v)[u];
    P d = Permutation::e();
    std::shuffle(d.begin(), d.end(), rng);
    if (old && rng() % 2) d = *old;
    Result expected = !old ? Result::merged :
                      *old == d ? Result::already_satisfied : Result::contradiction;
    switch (rng() % 3) {
        case 0: check(uf.merge(u, v, d) == !old); break;
        case 1: check(uf.try_merge(u, v, d) == expected); break;
        case 2: check(uf.add_constraint(u, v, d) == (expected != Result::contradiction)); break;
    }
    if (!old) {
        g[v].emplace_back(u, d);
        g[u].emplace_back(v, Permutation::inv(d));
    }
}

template <class UF, class... Time>
void verify(const UF& uf, const Graph& g, Time... t) {
    int n = int(g.size()), count = 0;
    for (int v = 0; v < n; ++v) {
        auto w = bfs(g, v);
        auto [r, d] = uf.find(v, t...);
        check(r == uf.root(v, t...) && w[r] && d == Permutation::inv(*w[r]));
        check(r == uf.leader(v, t...) && d == uf.potential(v, t...));
        if constexpr (sizeof...(t) == 0) check(d == uf.weight(v));
        else check(d == uf.weight_at(v, t...));
        count += r == v;
        int size = 0;
        for (int u = 0; u < n; ++u) {
            check(uf.same(u, v, t...) == w[u].has_value());
            check(uf.try_diff(u, v, t...) == w[u]);
            P e = Permutation::e();
            check(uf.consistent(u, v, e, t...) == (!w[u] || *w[u] == e));
            if (!w[u]) continue;
            ++size;
            check(uf.diff(u, v, t...) == *w[u]);
            if constexpr (sizeof...(t) == 0) check(uf.weight(u, v) == *w[u]);
        }
        check(uf.size(v, t...) == size);
    }
    check(uf.component_count(t...) == count);
}

using Rollback = RollbackPotentializedUnionFind<Permutation>;
using Persistent = PartiallyPersistentPotentializedUnionFind<Permutation>;

void test_rollback(int n, std::mt19937& rng) {
    Rollback uf(n);
    std::vector<Graph> states(1, Graph(n));
    check(!uf.undo());
    for (int step = 0; step < 160; ++step) {
        auto t = uf.snapshot();
        if (t && rng() % 5 == 0) {
            std::size_t target = rng() % (t + 1);
            uf.rollback(target);
            states.resize(target + 1);
        } else if (t && rng() % 4 == 0) {
            check(uf.undo());
            states.pop_back();
        } else {
            states.push_back(states.back());
            update(uf, states.back(), rng);
        }
        check(uf.snapshot() + 1 == states.size());
        verify(uf, states.back());
    }
    uf.rollback(0);
    check(!uf.undo());
    verify(uf, states.front());
}

void test_persistent(int n, std::mt19937& rng) {
    Persistent uf(n);
    std::vector<Graph> states(1, Graph(n));
    using Timestamp = std::optional<std::size_t>;
    std::vector<std::vector<Timestamp>> first(n, std::vector<Timestamp>(n));
    for (int step = 0; step < 60; ++step) {
        if (step > 0) {
            states.push_back(states.back());
            update(uf, states.back(), rng);
        }
        check(uf.time() == states.size() - 1);
        verify(uf, states.back());
        for (int v = 0; v < n; ++v) {
            auto w = bfs(states.back(), v);
            for (int u = 0; u < n; ++u) {
                if (!first[v][u] && w[u]) first[v][u] = uf.time();
                check(uf.first_connected(u, v) == first[v][u]);
            }
        }
    }
    for (std::size_t t = 0; t < states.size(); ++t) verify(uf, states[t], t);
}

using Add = PotentialAdditiveGroup<>;

void test_boundaries() {
    verify(Rollback(0), Graph{});
    verify(Persistent(0), Graph{}, 0);
    RollbackPotentializedUnionFind<Add> r(3);
    check(r.merge(1, 0, 4));
    auto t = r.snapshot();
    check(!r.merge(1, 0, -123));
    check(!r.add_constraint(0, 1, 4));
    check(r.undo() && r.undo() && r.snapshot() == t);
    check(r.merge(1, 2, -3) && r.diff(2, 0) == 7);
    r.rollback(t);
    check(r.diff(0, 1) == -4 && !r.try_diff(0, 2));
    check(r.merge(2, 1, 6) && r.diff(2, 0) == 10);
    r.reset(2);
    check(!r.undo() && r.component_count() == 2);

    PartiallyPersistentPotentializedUnionFind<Add> p(3);
    check(p.merge(1, 0, 4));
    check(p.try_merge(0, 1, -4) == Result::already_satisfied);
    check(!p.add_constraint(0, 1, 4));
    check(p.merge(1, 2, -3));
    check(p.time() == 4 && p.first_connected(2, 0) == 4);
    check(p.diff(2, 0, 4) == 7 && !p.try_diff(2, 0, 3));
    check(p.size(0, 2) == 2 && p.component_count(3) == 2);
    p.reset(2);
    check(p.time() == 0 && p.component_count(0) == 2 && !p.first_connected(0, 1));
}
} // namespace

int main() {
    test_boundaries();
    std::mt19937 rng(67542);
    for (int n = 1; n <= 16; ++n) {
        test_rollback(n, rng);
        test_persistent(n, rng);
    }
    std::cout << "potentialized_history OK\n";
}
