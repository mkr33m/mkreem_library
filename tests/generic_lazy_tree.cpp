#include "../Graph/HeavyLightLazy.hpp"

#include <algorithm>
#include <cstdlib>
#include <numeric>
#include <random>
#include <vector>

namespace {

using ll = long long;
struct Affine {
    int a, b;
    Affine(int a, int b) : a(a), b(b) {}
    bool operator==(const Affine& f) const { return a == f.a && b == f.b; }
};
Affine compose(Affine f, Affine g) { return {f.a * g.a, f.a * g.b + f.b}; }

// 先頭から 1, 2, ... を掛けた重み付き和で、順序の違いも検出する。
struct Weighted {
    ll sum, weighted;
    int len;
    Weighted(ll s, ll w, int n) : sum(s), weighted(w), len(n) {}
};
Weighted join(Weighted x, Weighted y) {
    return {x.sum + y.sum, x.weighted + y.weighted + x.len * y.sum, x.len + y.len};
}
Weighted unit() { return {0, 0, 0}; }
Weighted act(Affine f, Weighted x, int len) {
    if (len <= 0 || len != x.len) std::abort();
    return {f.a * x.sum + f.b * len, f.a * x.weighted + 1LL * f.b * len * (len + 1) / 2, len};
}
using Ordered = LazyAction<Weighted, join, unit, Affine, act, compose>;

struct Sum {
    using S = ll;
    using F = Affine;
    static S op(S x, S y) { return x + y; }
    static S e() { return 0; }
    static S mapping(F f, S x, int n) { return f.a * x + f.b * n; }
    static F composition(F f, F g) { return compose(f, g); }
    static F id() { return {1, 0}; }
};

std::mt19937 rng(702311);
int pick(int n) { return int(rng() % n); }

void check(int n, bool edges) {
    const int root = n - 1, m = n - int(edges);
    Tree<> tree(n, root);
    std::vector<int> parent(n), size(n, 1), eid(n, -1), order, pos(n), children_ids(n - 1);
    std::vector<std::vector<int>> children(n);
    for (int v = 0; v < root; ++v) {
        parent[v] = v + 1 + pick(root - v);
        size[parent[v]] += size[v];
    }
    std::iota(children_ids.begin(), children_ids.end(), 0);
    std::shuffle(children_ids.begin(), children_ids.end(), rng);
    for (int i = 0; i < n - 1; ++i) {
        int v = children_ids[i], p = parent[v];
        eid[v] = i;
        children[p].push_back(v);
        tree.add_edge(v, p);
    }
    if (edges) tree.build();
    auto id = [&](int v) { return edges ? eid[v] : v; };
    auto dfs = [&](auto self, int v) -> void {
        pos[v] = int(order.size());
        if (!edges || v != root) order.push_back(id(v));
        int heavy = -1;
        for (int u : children[v]) if (heavy == -1 || size[u] > size[heavy]) heavy = u;
        if (heavy != -1) self(self, heavy);
        for (int u : children[v]) if (u != heavy) self(self, u);
    };
    dfs(dfs, root);
    auto path = [&](int u, int v) {
        std::vector<int> a, b;
        // 親の番号は必ず大きい。小さい方を上げると LCA で出会う。
        while (u != v) {
            if (u < v) { a.push_back(id(u)); u = parent[u]; }
            else { b.push_back(id(v)); v = parent[v]; }
        }
        if (!edges) a.push_back(id(u));
        a.insert(a.end(), b.rbegin(), b.rend());
        return a;
    };

    std::vector<ll> a(m);
    std::vector<Weighted> values, flat;
    std::vector<int> index(m);
    for (ll& x : a) {
        x = pick(51) - 25;
        values.emplace_back(x, x, 1);
    }
    for (int i : order) {
        index[i] = int(flat.size());
        flat.push_back(values[i]);
    }
    const auto target = edges ? HeavyLightTarget::Edge : HeavyLightTarget::Vertex;
    HeavyLightLazyFor<Ordered> hld(tree, values, target);
    HeavyLightLazyFor<Sum, true> sum(tree, a, target);
    LazySegtreeFor<Ordered> seg(flat);
    const auto& ordered = hld;
    const auto& sums = sum;
    const auto& array = seg;
    auto verify = [&](const std::vector<int>& ids, Weighted x, ll s) {
        ll total = 0, weighted = 0;
        int len = 0;
        for (int i : ids) {
            total += a[i];
            weighted += ++len * a[i];
        }
        if (s != total || x.sum != total || x.weighted != weighted || x.len != len) std::abort();
    };
    // 遅延中に単位作用を重ね、2 回の反転が単位作用に戻ることも確認する。
    sum.apply_subtree(root, {-1, 8});
    sum.apply_path(root, 0, Sum::id());
    sum.apply_subtree(root, {-1, 8});
    for (int i = 0; i < m; ++i) verify({i}, ordered.get(i), sums.get(i));
    for (int step = 0; step < 500; ++step) {
        int u = pick(n), v = pick(n), w = step % 7 == 0 ? root : pick(n);
        int l = pos[w] + int(edges && w != root), r = l + size[w] - int(edges);
        std::vector<int> subtree(order.begin() + l, order.begin() + r);
        Affine f(pick(3) - 1, pick(21) - 10);
        int kind = step % 7 == 0 ? 0 : pick(5);
        if (kind == 0) {
            hld.apply_subtree(w, f);
            sum.apply_subtree(w, f);
            seg.apply(l, r, f);
            for (int i : subtree) a[i] = f.a * a[i] + f.b;
        } else if (kind == 1) {
            hld.apply_path(u, v, f);
            sum.apply_path(u, v, f);
            for (int i : path(u, v)) {
                a[i] = f.a * a[i] + f.b;
                seg.apply(index[i], f);
            }
        } else if (m && kind == 2) {
            int i = pick(m);
            a[i] = f.b;
            hld.set(i, {f.b, f.b, 1});
            sum.set(i, f.b);
            seg.set(index[i], {f.b, f.b, 1});
        } else if (m && kind == 3) {
            int i = pick(m);
            a[i] = f.a * a[i] + f.b;
            hld.apply(i, f);
            sum.apply(i, f);
            seg.apply(index[i], f);
        }
        verify(path(u, v), ordered.prod_path(u, v), sums.prod_path(u, v));
        verify(path(v, u), ordered.prod_path(v, u), sums.prod_path(v, u));
        verify(subtree, ordered.prod_subtree(w), sums.prod_subtree(w));
        verify(subtree, array.prod(l, r), sums.prod_subtree(w));
    }
    for (int i = 0; i < m; ++i) verify({i}, ordered.get(i), sums.get(i));
    verify(order, array.all_prod(), sums.prod_subtree(root));
}

} // namespace

int main() {
    for (int n : {1, 2, 5, 8, 15, 16, 17, 33, 65}) {
        check(n, false);
        check(n, true);
    }
}
