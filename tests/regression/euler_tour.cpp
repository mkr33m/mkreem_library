#include "../../Graph/EulerTour.hpp"

#include <algorithm>
#include <array>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <numeric>
#include <random>
#include <vector>

namespace {
#define CHECK(x) do { if (!(x)) { \
    std::cerr << "Euler tour check failed on line " << __LINE__ << ": " #x << '\n'; \
    std::abort(); \
} } while (false)

std::mt19937 rng(31415926);
int pick(int n) { return int(rng() % n); }
using Perm = std::array<int, 4>;
Perm one() { return {0, 1, 2, 3}; }
Perm permute() {
    auto p = one();
    std::shuffle(p.begin(), p.end(), rng);
    return p;
}
Perm compose(Perm p, Perm q) {
    for (int& i : p) i = q[i];
    return p;
}
Perm inverse(Perm p) {
    Perm q{};
    for (int i = 0; i < 4; ++i) q[p[i]] = i;
    return q;
}

// 小さい木の比較用。根ごとに DFS をやり直し、経路は親をたどって列挙する。
struct Oracle {
    std::vector<int> parent, edge, order, in, out;
    int timer = 0;

    Oracle(const Tree<>& t, int r)
        : parent(t.size(), -1), edge(t.size(), -1), in(t.size()), out(t.size()) {
        dfs(t, r);
    }
    void dfs(const Tree<>& t, int v) {
        in[v] = timer++;
        order.push_back(v);
        for (auto a : t[v]) if (a.to != parent[v]) {
            parent[a.to] = v;
            edge[a.to] = a.id;
            dfs(t, a.to);
        }
        out[v] = timer++;
    }
    bool contains(int u, int v) const { return in[u] <= in[v] && out[v] <= out[u]; }
    std::vector<int> path(int v) const {
        std::vector<int> ans;
        for (; v != -1; v = parent[v]) ans.push_back(v);
        std::reverse(ans.begin(), ans.end());
        return ans;
    }
};

void test_order(const Tree<>& t, const std::vector<Oracle>& all) {
    int n = t.size(), root = t.get_root();
    const auto& base = all[root];
    std::vector<Perm> a(n), b(n - 1);
    std::generate(a.begin(), a.end(), permute);
    std::generate(b.begin(), b.end(), permute);
    EulerTour_Monoid<Perm, compose, one> m(t, a, b);
    EulerTour_Group<Perm, compose, one, inverse> g(t, a, b);
    CHECK(m.size() == n && g.get_root() == root);
    for (int i = 0; i < n; ++i) {
        int v = base.order[i];
        CHECK(g.vertex_at(i) == v);
        CHECK(g.enter(v) == base.in[v] && g.leave(v) == base.out[v]);
        CHECK(g.vertex_to_edge(v) == base.edge[v]);
        if (v != root) CHECK(g.edge_to_vertex(base.edge[v]) == v);
        CHECK(m.subtree_range(v) == std::make_pair(i, i + (base.out[v] - base.in[v] + 1) / 2));
    }
    for (int step = 0; step < 120; ++step) {
        int u = pick(n), v = pick(n), r = pick(n);
        Perm x = permute();
        if (step % 2 || n == 1) {
            int i = pick(n);
            if (step % 4 == 1) {
                a[i] = x;
                m.set_vertex(i, x);
                g.set_vertex(i, x);
            } else {
                a[i] = compose(a[i], x);
                m.add_vertex(i, x);
                g.add_vertex(i, x);
            }
            CHECK(m.get_vertex(i) == a[i] && g.get_vertex(i) == a[i]);
        } else {
            int i = pick(n - 1);
            if (step % 4 == 0) {
                b[i] = x;
                m.set_edge(i, x);
                g.set_edge(i, x);
            } else {
                b[i] = compose(b[i], x);
                m.add_edge(i, x);
                g.add_edge(i, x);
            }
            CHECK(m.get_edge(i) == b[i] && g.get_edge(i) == b[i]);
        }
        auto p = all[u].path(v);
        int w = u;
        while (!base.contains(w, v)) w = base.parent[w];
        CHECK(g.lca(u, v) == w && g.is_ancestor(u, v) == (w == u));
        Perm pv = one(), pe = one();
        for (int i = 0; i < int(p.size()); ++i) {
            CHECK(g.jump(u, v, i) == p[i]);
            pv = compose(pv, a[p[i]]);
            if (i) pe = compose(pe, b[all[u].edge[p[i]]]);
        }
        CHECK(g.jump(u, v, int(p.size())) == -1);
        CHECK(g.path_prod_vertex(u, v) == pv && m.path_prod_vertex(u, v) == pv);
        CHECK(g.path_prod_edge(u, v) == pe && m.path_prod_edge(u, v) == pe);
        pv = pe = one();
        for (int z : base.path(v)) {
            pv = compose(pv, a[z]);
            if (z != root) pe = compose(pe, b[base.edge[z]]);
        }
        CHECK(g.prod_vertex(v) == pv && g.prod_edge(v) == pe);
        pv = pe = one();
        for (int z : all[w].path(v)) {
            pv = compose(pv, a[z]);
            if (z != w) pe = compose(pe, b[base.edge[z]]);
        }
        CHECK(g.ancestor_prod_vertex(w, v) == pv && g.ancestor_prod_edge(w, v) == pe);

        // 根の変更で変わるのは集合だけ。非可換積の順序は元の DFS 順。
        Perm sv = one(), se = one(), ov = one(), oe = one(), desc = one();
        for (int z : base.order) {
            if (all[r].contains(v, z)) {
                sv = compose(sv, a[z]);
                if (z != root && all[r].contains(v, base.parent[z]))
                    se = compose(se, b[base.edge[z]]);
            }
            if (!base.contains(v, z)) {
                ov = compose(ov, a[z]);
                if (z != root) oe = compose(oe, b[base.edge[z]]);
            } else if (v != z) {
                desc = compose(desc, a[z]);
            }
        }
        CHECK(m.prod_subtree_vertex(v, r) == sv && m.prod_subtree_edge(v, r) == se);
        CHECK(m.prod_outside_vertex(v) == ov && m.prod_outside_edge(v) == oe);
        CHECK(m.prod_descendants_vertex(v) == desc);
        CHECK(m.prod_vertex(v) == compose(a[v], desc));
    }
}

struct Total {
    long long sum;
    int count;
};
Total merge(Total a, Total b) { return {a.sum + b.sum, a.count + b.count}; }
Total empty_total() { return {0, 0}; }
struct Action {
    int mul, add;
};
Total apply(Action f, Total x) { return {x.sum * f.mul + x.count * f.add, x.count}; }
Action combine(Action f, Action g) { return {f.mul * g.mul, f.mul * g.add + f.add}; }
Action identity() { return {1, 0}; }

template<class Tour>
void test_search(Tour& t, const Oracle& base, int v) {
    std::vector<int> vs, es;
    for (int z : base.order) if (base.contains(v, z)) {
        vs.push_back(z);
        if (z != v) es.push_back(base.edge[z]);
    }
    const auto [l, r] = t.subtree_range(v);
    int k = pick(int(vs.size()) + 2);
    auto ok = [k](Total x) { return x.count <= k; };
    int nv = int(vs.size()), ne = int(es.size());
    CHECK(t.find_first_vertex(v, ok) == (k < nv ? vs[k] : -1));
    CHECK(t.find_last_vertex(v, ok) == (k < nv ? vs[nv - 1 - k] : -1));
    CHECK(t.find_first_edge(v, ok) == (k < ne ? es[k] : -1));
    CHECK(t.find_last_edge(v, ok) == (k < ne ? es[ne - 1 - k] : -1));
    CHECK(t.max_right_vertex(v, ok) == std::min(l + k, r));
    CHECK(t.min_left_vertex(v, ok) == std::max(r - k, l));
    CHECK(t.max_right_edge(v, ok) == std::min(l + 1 + k, r));
    CHECK(t.min_left_edge(v, ok) == std::max(r - k, l + 1));
}

void test_lazy(const Tree<>& t, const std::vector<Oracle>& all) {
    int n = t.size(), root = t.get_root();
    const Oracle& base = all[root];
    std::vector<Total> a(n, {0, 1}), b(n - 1, {0, 1});
    EulerTour_Monoid<Total, merge, empty_total> m(t, a, b);
    EulerTour_Lazy<Total, merge, empty_total, Action, apply, combine, identity> l(t, a, b);
    for (int step = 0; step < 100; ++step) {
        int u = pick(n), v = pick(n), r = pick(n);
        Action f{pick(2), pick(21) - 10};
        int kind = step % 5;
        if (kind == 0) {
            l.apply_subtree_vertex(u, f, r);
            l.apply_subtree_edge(u, f, r);
        } else if (kind == 1) {
            l.apply_outside_vertex(u, f);
            l.apply_outside_edge(u, f);
        } else if (kind == 2) {
            l.apply_subtree_vertex(u, f);
            l.apply_subtree_edge(u, f);
        } else if (kind == 3) {
            l.apply_descendants_vertex(u, f);
        } else {
            l.set_vertex(u, {f.add, 1});
            l.add_vertex(u, {f.mul, 0});
            a[u] = {f.add + f.mul, 1};
            if (u != root) {
                int i = base.edge[u];
                l.apply_edge(i, f);
                b[i] = apply(f, b[i]);
            }
        }
        auto selected = [&](int z) {
            if (kind == 0) return all[r].contains(u, z);
            if (kind == 1) return !base.contains(u, z);
            if (kind == 2) return base.contains(u, z);
            return kind == 3 && z != u && base.contains(u, z);
        };
        long long sv = 0, se = 0, ov = 0, oe = 0;
        for (int z : base.order) {
            if (selected(z)) a[z] = apply(f, a[z]);
            if (all[r].contains(v, z)) sv += a[z].sum;
            if (!base.contains(v, z)) ov += a[z].sum;
            if (z == root) continue;
            int p = base.parent[z], i = base.edge[z];
            if (kind < 3 && selected(z) && selected(p)) b[i] = apply(f, b[i]);
            if (all[r].contains(v, z) && all[r].contains(v, p)) se += b[i].sum;
            if (!base.contains(v, z)) oe += b[i].sum;
        }
        CHECK(l.prod_subtree_vertex(v, r).sum == sv && l.prod_subtree_edge(v, r).sum == se);
        CHECK(l.prod_outside_vertex(v).sum == ov && l.prod_outside_edge(v).sum == oe);
        CHECK(l.get_vertex(v).sum == a[v].sum);
        if (v != root) CHECK(l.get_edge(base.edge[v]).sum == b[base.edge[v]].sum);
        test_search(m, base, v);
        test_search(l, base, v);
    }
}

using LL = long long;
int calls = 0;
LL plus_count(LL a, LL b) { ++calls; return a + b; }
LL zero() { return 0; }
LL plus_ll(LL a, LL b) { return a + b; }
LL apply_sum(LL f, LL x, int len) { return x + f * len; }

void test_lazy_length() {
    Tree<> t(5);
    t.add_edge(0, 1);
    t.add_edge(0, 2);
    t.add_edge(1, 3);
    t.add_edge(1, 4);
    EulerTour_Lazy<LL, plus_ll, zero, LL, apply_sum, plus_ll, zero> m(
        t, std::vector<LL>(5), std::vector<LL>(4));
    m.apply_subtree_vertex(0, 2);
    m.apply_subtree_edge(0, 3);
    m.apply_subtree_vertex(0, 4, 3); // 根を 3 としたときの頂点 0, 2
    m.apply_subtree_edge(0, 5, 3);
    CHECK(m.all_prod_vertex() == 18 && m.prod_vertex(1) == 6);
    CHECK(m.all_prod_edge() == 17 && m.prod_edge(1) == 6);
    CHECK(m.prod_edge(0, 3) == 8 && m.get_edge(0) == 3);
}
LL neg(LL a) { return -a; }

void test_abelian(const Tree<>& t, const std::vector<Oracle>& all) {
    int n = t.size(), root = t.get_root();
    std::vector<LL> a(n, 3), b(n - 1, 5);
    EulerTour_AbelianGroup<LL, plus_count, zero, neg> g(t, a, b);
    EulerTourSum<LL> s(t, a, b);
    EulerTourXor<LL> x(t, a, b);
    for (int step = 0; step < 100; ++step) {
        int u = pick(n), v = pick(n), r = pick(n);
        LL d = pick(501);
        if (step % 2 || n == 1) {
            g.add_vertex(v, d);
            s.add_vertex(v, d);
            a[v] += d;
            x.set_vertex(v, a[v]);
        } else {
            int i = pick(n - 1);
            g.set_edge(i, d);
            s.set_edge(i, d);
            x.add_edge(i, b[i] ^ d);
            b[i] = d;
        }
        LL pv = 0, pe = 0, xv = 0, xe = 0;
        for (int z : all[u].path(v)) {
            pv += a[z];
            xv ^= a[z];
            if (z == u) continue;
            pe += b[all[u].edge[z]];
            xe ^= b[all[u].edge[z]];
        }
        CHECK(g.path_prod_vertex(u, v) == pv && g.path_prod_edge(u, v) == pe);
        CHECK(s.path_sum_vertex(u, v) == pv && s.path_sum_edge(u, v) == pe);
        CHECK(x.path_prod_vertex(u, v) == xv && x.path_prod_edge(u, v) == xe);
        LL sv = 0, se = 0;
        xv = xe = 0;
        for (int z : all[r].order) if (all[r].contains(v, z)) {
            sv += a[z];
            xv ^= a[z];
            if (z == v) continue;
            se += b[all[r].edge[z]];
            xe ^= b[all[r].edge[z]];
        }
        CHECK(g.prod_subtree_vertex(v, r) == sv && g.prod_subtree_edge(v, r) == se);
        CHECK(s.subtree_sum_vertex(v, r) == sv && s.subtree_sum_edge(v, r) == se);
        CHECK(x.prod_subtree_vertex(v, r) == xv && x.prod_subtree_edge(v, r) == xe);
        pv = pe = 0;
        for (int z : all[root].path(v)) {
            pv += a[z];
            if (z != root) pe += b[all[root].edge[z]];
        }
        CHECK(g.prod_vertex(v) == pv && g.prod_edge(v) == pe);
    }
}

void test_costs() {
    const int n = 4096;
    Tree<> star(n);
    for (int i = 1; i < n; ++i) star.add_edge(0, i, i);
    std::vector<LL> values(n, 1);
    calls = 0;
    EulerTour_Monoid<LL, plus_count, zero> m(star, values);
    CHECK(calls <= 2 * n);
    CHECK(m.all_prod_vertex() == n && m.all_prod_edge() == m.prod_edge(0));
    CHECK(m.prod_edge(0) == 1LL * n * (n - 1) / 2);
    calls = 0;
    EulerTour_Group<LL, plus_count, zero, neg> g(star, values);
    CHECK(calls <= 8 * n);
    // 星の葉では入退場の共通祖先までで打ち切れば更新の合計は線形。
    calls = 0;
    for (int i = 1; i < n; ++i) g.set_edge(i - 1, 2 * i);
    CHECK(calls <= 8 * n);
    g.prepare_path_edge();
    g.prepare_path_vertex();
    m.prepare_path_vertex();
    m.prepare_path_edge();
    CHECK(g.path_prod_edge(1, n - 1) == 2 * n);
    calls = 0;
    EulerTour_AbelianGroup<LL, plus_count, zero, neg> ag(star, values);
    CHECK(calls <= 16 * n);
    CHECK(ag.prod_edge(n - 1) == n - 1);
}

template<class F>
void invalid(F f) {
    try {
        f();
    } catch (const std::invalid_argument&) {
        return;
    }
    CHECK(false);
}

void test_bounds() {
    invalid([] { EulerTourIndex t(Tree<>(0)); });
    invalid([] { EulerTourIndex t(Tree<>(2, 2)); });
    invalid([] { EulerTourIndex t(Tree<>(3)); });
    invalid([] {
        Tree<> tree(3);
        tree.add_edge(0, 1);
        tree.add_edge(0, 1);
        EulerTourIndex t(tree);
    });
    invalid([] { EulerTour_Monoid<LL, plus_count, zero> m(Tree<>(1), {}); });
    invalid([] { EulerTour_Group<LL, plus_count, zero, neg> g(Tree<>(1), {0}, {0}); });

    Tree<> t(3);
    t.add_directed_edge(0, 1, 4);
    t.add_directed_edge(0, 2, 7);
    t.build();
    const LL lo = std::numeric_limits<LL>::min(), hi = std::numeric_limits<LL>::max();
    EulerTourSum<> sums(t, {0, lo, hi});
    CHECK(sums.path_sum_vertex(1, 2) == -1 && sums.subtree_sum_edge(0) == 11);
    CHECK(sums.prod_vertex(1) == lo && sums.prod_vertex(2) == hi);
    sums.set_vertex(1, 0);
    CHECK(sums.all_prod_vertex() == hi && sums.path_sum_vertex(1, 2) == hi);

    const int n = 200000;
    Tree<> chain(n, n - 1);
    for (int i = 1; i < n; ++i) chain.add_edge(i - 1, i);
    EulerTour_Group<LL, plus_count, zero, neg> g(chain);
    CHECK(g.prod_edge(0) == n - 1 && g.prod_vertex(0) == 0);
    CHECK(g.kth_ancestor(0, n - 1) == n - 1 && g.kth_ancestor(0, n) == -1);
    CHECK(g.jump(n - 1, 0, -1) == -1);
    g.set_vertex(n / 2, 7);
    CHECK(g.path_prod_vertex(0, n - 1) == 7);
}
} // namespace

int main() {
    for (int trial = 0; trial < 100; ++trial) {
        int n = trial < 20 ? trial + 1 : 1 + pick(35);
        Tree<> t(n, pick(n));
        std::vector<int> ids(n);
        std::iota(ids.begin(), ids.end(), 0);
        std::shuffle(ids.begin(), ids.end(), rng);
        for (int i = 1; i < n; ++i) {
            int p = trial % 5 == 0 ? 0 : trial % 5 == 1 ? i - 1 : pick(i);
            t.add_edge(ids[i], ids[p], 1 + pick(50));
        }
        if (trial % 2) t.build();
        std::vector<Oracle> all;
        for (int r = 0; r < n; ++r) all.emplace_back(t, r);
        test_order(t, all);
        test_lazy(t, all);
        test_abelian(t, all);
    }
    test_lazy_length();
    test_costs();
    test_bounds();
}
