#include "../Graph/CentroidDecomposition.hpp"
#include "../Graph/VirtualTree.hpp"
#include "../Graph/EulerTourIndex.hpp"
#include "../Graph/LCA.hpp"
#include "../DataStructure/LazySegtree.hpp"
#include "../DataStructure/Segtree.hpp"
#include <algorithm>
#include <cassert>
#include <numeric>
#include <random>
#include <stdexcept>
#include <vector>

namespace {
int add(int x, int y) { return x + y; }
int zero() { return 0; }
using Numbers = std::vector<int>;
std::mt19937 rng(213715);

void check_tree(int n, bool directed) {
    int root = int(rng() % n);
    Tree<long long> tree(n, root);
    // 親からの BFS で外向き木を作るため、いったん無向木に全辺を追加。
    Tree<long long> graph(n, root);
    for (int v = 1; v < n; ++v) graph.add_edge(v, rng() % v, int(rng() % 23) - 8);
    std::vector<std::vector<Numbers>> paths(n, std::vector<Numbers>(n));
    std::vector<std::vector<long long>> dist(n, std::vector<long long>(n));
    for (int s = 0; s < n; ++s) {
        auto& from = paths[s];
        from[s] = {s};
        Numbers queue{s};
        for (int i = 0; i < n; ++i) {
            int v = queue[i];
            for (auto e : graph[v]) if (from[e.to].empty()) {
                from[e.to] = from[v];
                from[e.to].push_back(e.to);
                dist[s][e.to] = dist[s][v] + e.cost;
                queue.push_back(e.to);
                if (s == root) {
                    if (directed) tree.add_directed_edge(v, e.to, e.cost);
                    else tree.add_edge(v, e.to, e.cost);
                }
            }
        }
    }

    auto is_on = [&](int u, int v, int x) {
        const auto& path = paths[u][v];
        return std::find(path.begin(), path.end(), x) != path.end();
    };
    auto ancestor = [&](int u, int v) { return is_on(root, v, u); };
    auto common = [&](int u, int v) {
        for (int x : paths[u][root]) if (ancestor(x, v)) return x;
        return -1;
    };
    if (rng() % 2) tree.build();
    HeavyLightDecomposition hld(tree);
    tree.build();
    LCA lca(tree);
    for (int v = 0; v < n; ++v) {
        assert(hld.chain_vertex_at(hld.chain_pos(v)) == v);
        if (v != root) assert(hld.chain_edge_pos(hld.vertex_to_edge(v)) == hld.chain_pos(v));
        for (int u = 0; u < n; ++u) {
            assert(lca.is_ancestor(u, v) == ancestor(u, v));
            assert(lca.lca(u, v) == common(u, v));
            for (int p = 0; p < n; ++p)
                assert(lca.is_on_path(u, v, p) == is_on(u, v, p));
        }
    }
    RangeAddSetSum<> seg(n);
    Numbers added(n);
    Segtree<int, add, zero> ones(Numbers(n, 1));
    for (int it = 0; it < 100; ++it) {
        int u = rng() % n, v = rng() % n;
        hld.for_each_path(u, v, [&](int l, int r) { seg.add(l, r, 1); });
        for (int x : paths[u][v]) ++added[x];
        for (bool edges : {false, true}) {
            Numbers want, got;
            if (!edges) want = paths[u][v];
            else {
                int x = u;
                for (int y : paths[u][v]) {
                    if (x != y)
                        for (const auto& e : tree[ancestor(x, y) ? x : y])
                            if (e.to == (ancestor(x, y) ? y : x)) want.push_back(e.id);
                    x = y;
                }
            }
            hld.for_each_path(u, v, edges, [&](int l, int r, bool rev) {
                assert(0 <= l && l < r && r <= n);
                for (int i = 0; i < r - l; ++i) {
                    int x = hld.chain_vertex_at(rev ? r - 1 - i : l + i);
                    got.push_back(edges ? hld.vertex_to_edge(x) : x);
                }
            });
            assert(want == got);
            int k = int(rng() % (want.size() + 1)), skip = k;
            bool found = false;
            int id = hld.find_first_on_path(u, v, edges, [&](int l, int r, bool rev) {
                assert(!found);
                int sum = ones.prod(l, r);
                if (skip >= sum) {
                    skip -= sum;
                    return -1;
                }
                found = true;
                auto ok = [&](int x) { return x <= skip; };
                return rev ? ones.min_left(r, ok) - 1 : ones.max_right(l, ok);
            });
            assert(id == (k == int(want.size()) ? -1 : want[k]));
        }
    }
    for (int i = 0; i < n; ++i) assert(seg.get(hld.chain_pos(i)) == added[i]);

    VirtualTree vt;
    for (int it = 0; it < 48; ++it) {
        Numbers keys(it == 0 ? 0 : rng() % (n + 3)), selected(n), expected(n);
        for (int& v : keys) {
            v = rng() % n;
            selected[v] = expected[v] = 1;
        }
        for (int u : keys) for (int v : keys) expected[common(u, v)] = 1;
        if (it % 2) {
            std::sort(keys.begin(), keys.end(), [&](int u, int v) { return hld.in(u) < hld.in(v); });
        }
        vt.build(hld, keys);
        assert(vt.empty() == keys.empty());
        Numbers stack;
        int i = 0;
        for (int v : tree.get_order()) if (expected[v]) {
            assert(i < vt.size() && vt.vertex[i] == v && vt.marked[i] == selected[v]);
            while (!stack.empty() && !ancestor(vt.vertex[stack.back()], v)) stack.pop_back();
            assert(vt.parent[i] == (i == 0 ? -1 : stack.back()));
            int p = i == 0 ? v : vt.vertex[vt.parent[i]];
            assert(vt.length[i] == int(paths[p][v].size()) - 1);
            assert(vt.edge_weight(tree, i) == dist[p][v]);
            stack.push_back(i++);
        }
        assert(i == vt.size());
    }

    CentroidDecomposition cd(graph);
    CentroidDecomposition compact(graph, false);
    assert(!compact.has_distances() && cd.has_distances());
    assert(cd.order() == compact.order());
    assert(cd.parent(cd.root()) == -1 && cd.depth(cd.root()) == 0);
    assert(cd.component_size(cd.root()) == n);
    for (int c = 0; c < n; ++c) {
        auto [first, last] = cd.component_range(c);
        assert(cd.vertex_at(first) == c && cd.component_size(c) == last - first);
        int next = first + 1;
        cd.for_each_branch(c, [&](int child, int l, int r) {
            assert(l == next && l < r && cd.parent(child) == c);
            assert(cd.component_range(child) == std::make_pair(l, r));
            assert(r - l <= cd.component_size(c) / 2 && cd.depth(child) == cd.depth(c) + 1);
            for (int i = l; i < r; ++i) for (int j = first + 1; j < last; ++j)
                assert(is_on(cd.vertex_at(i), cd.vertex_at(j), c) == (j < l || r <= j));
            next = r;
        });
        assert(next == last);
        int prev = -1;
        cd.for_each_ancestor(c, [&](int a, long long d, int child) {
            assert(prev == child && (prev < 0 ? a == c : a == cd.parent(prev)));
            assert(d == dist[c][a] && d == cd.distance_to_ancestor(c, a));
            prev = a;
        });
        assert(prev == cd.root());
        for (int u = 0; u < n; ++u) {
            assert(cd.distance(u, c) == dist[u][c]);
            assert(is_on(u, c, compact.lca(u, c)));
        }
    }
}

void check_deep_tree() {
    constexpr int n = 200000;
    Tree<> t(n, n - 1);
    for (int i = 1; i < n; ++i) t.add_edge(i - 1, i);
    {
        EulerTourIndex index(t);
        Numbers vertices(n);
        std::iota(vertices.rbegin(), vertices.rend(), 0);
        VirtualTree vt(index, vertices);
        assert(vt.vertex == vertices && vt.parent[n - 1] == n - 2);
        int total = 0;
        index.for_each_path(0, n - 1, true, [&](int l, int r, bool rev) {
            assert(rev);
            total += r - l;
        });
        assert(total == n - 1);
    }
    CentroidDecomposition cd(t);
    assert(cd.distance(0, n - 1) == n - 1);
    for (int v = 0; v < n; ++v) assert(cd.depth(v) <= 17);
}
} // namespace

int main() {
    for (int i = 0; i < 180; ++i) check_tree(1 + i % 33, i % 2);
    check_deep_tree();
    assert(CentroidDecomposition(Tree<>(0)).root() == -1);
    for (bool cycle : {false, true}) {
        Tree<> invalid(4);
        invalid.add_edge(0, 1);
        invalid.add_edge(1, 2);
        if (cycle) invalid.add_edge(2, 0);
        else invalid.add_directed_edge(2, 3);
        try {
            CentroidDecomposition cd(invalid);
            assert(false);
        } catch (const std::invalid_argument&) {}
    }
}
