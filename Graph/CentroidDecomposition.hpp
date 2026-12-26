#ifndef CentroidDecomposition_HPP
#define CentroidDecomposition_HPP

#include <cassert>
#include <stdexcept>
#include <utility>
#include <vector>
#include "Tree.hpp"

// 無向木の重心分解。分解木の各部分木を order_ 上の連続区間に置く。
// distance_[d][v] は深さ d の重心祖先から v までの重みの和（自身は除く）。
template <class W = int>
class CentroidDecomposition {
    std::vector<int> parent_, depth_, size_, pos_, order_;
    std::vector<std::vector<W>> distance_;
    bool with_distances_;

    // 未分解の頂点では、parent_ と size_ に今の根付き木の親と部分木サイズを持つ。
    void root_tree(const Tree<W>& tree) {
        parent_[0] = -1;
        order_[0] = 0;
        int tail = 1;
        for (int i = 0; i < tail; ++i) {
            int v = order_[i];
            for (const auto& e : tree[v]) {
                int u = e.to;
                if (u == parent_[v]) continue;
                if (parent_[u] != -2) throw std::invalid_argument("CentroidDecomposition: cycle");
                parent_[u] = v;
                order_[tail++] = u;
            }
        }
        if (tail != size()) throw std::invalid_argument("CentroidDecomposition: disconnected tree");
        for (int i = tail - 1; i > 0; --i) {
            int v = order_[i];
            size_[parent_[v]] += size_[v];
        }
    }

    // 半分を超える子へ根を移す。反転した辺の両端以外は更新不要。
    // 直上の重心からの距離もこの経路に沿って求め、脇の枝だけをキューに残す。
    int centroid(const Tree<W>& tree, int v, int first, W* dist) {
        const int total = size_[v], p = parent_[v];
        if (total == 1) return v;
        int prev = -1, tail = first;
        while (true) {
            int next = -1;
            for (const auto& e : tree[v]) {
                int u = e.to;
                if (u == prev || parent_[u] != v) continue;
                if (dist) dist[u] = dist[v] + e.cost;
                if (size_[u] > total / 2) {
                    next = u;
                    if (!dist) break;
                } else if (dist) {
                    order_[tail++] = u;
                }
            }
            if (next == -1) break;
            // 戻る側の大きさは必ず半分以下。通過した頂点だけを確定する。
            parent_[v] = next;
            size_[v] = total - size_[next];
            prev = v;
            v = next;
        }
        parent_[v] = p;
        size_[v] = total;
        // order_ の未確定区間をキューに使う。距離表なしなら常に空。
        for (int i = first; i < tail; ++i) {
            int u = order_[i];
            for (const auto& e : tree[u]) {
                if (parent_[e.to] != u) continue;
                dist[e.to] = dist[u] + e.cost;
                order_[tail++] = e.to;
            }
        }
        return v;
    }

    // 各枝は既に重心の隣接頂点を根とする木なので、サイズの再集計は不要。
    int split(const Tree<W>& tree, int start, int first, int d, const W& cost) {
        W* dist = nullptr;
        if (with_distances_ && d > 0) {
            if (int(distance_.size()) < d) distance_.emplace_back(size());
            dist = distance_[d - 1].data();
            dist[start] = cost;
        }
        int c = centroid(tree, start, first, dist);
        depth_[c] = d;
        pos_[c] = first;
        order_[first++] = c;
        if (size_[c] == 1) return first;
        for (const auto& e : tree[c]) {
            if (parent_[e.to] == c) first = split(tree, e.to, first, d + 1, e.cost);
        }
        return first;
    }

    void check_vertex(int v) const { assert(0 <= v && v < size()); (void)v; }

public:
    explicit CentroidDecomposition(const Tree<W>& tree, bool with_distances = true)
        : parent_(tree.size(), -2), depth_(tree.size()), size_(tree.size(), 1), pos_(tree.size()),
          order_(tree.size()), with_distances_(with_distances) {
        if (!size()) return;
        long long arcs = 0;
        for (int i = 0; i < size(); ++i) arcs += tree.get_degree(i);
        if (tree.edge_count() != size() - 1 || arcs != 2LL * (size() - 1))
            throw std::invalid_argument("CentroidDecomposition: expected an undirected tree");
        root_tree(tree);
        split(tree, 0, 0, 0, W(0));
    }

    int size() const { return int(parent_.size()); }
    int root() const { return size() ? order_[0] : -1; }
    int parent(int v) const { check_vertex(v); return parent_[v]; }
    int depth(int v) const { check_vertex(v); return depth_[v]; }
    int component_size(int v) const { check_vertex(v); return size_[v]; }
    int vertex_at(int i) const { check_vertex(i); return order_[i]; }
    const std::vector<int>& order() const { return order_; }
    std::pair<int, int> component_range(int v) const {
        check_vertex(v);
        return {pos_[v], pos_[v] + size_[v]};
    }

    // c を除いてできる成分ごとに、次の重心と order() 上の区間を返す。
    template <class F>
    void for_each_branch(int c, F&& visit) const {
        auto [l, r] = component_range(c);
        for (int i = l + 1; i < r; ) {
            int child = order_[i], j = i + size_[child];
            visit(child, i, j);
            i = j;
        }
    }

    bool has_distances() const { return with_distances_; }
    W distance_to_ancestor(int v, int c) const {
        check_vertex(v);
        check_vertex(c);
        assert(with_distances_ && pos_[c] <= pos_[v] && pos_[v] < pos_[c] + size_[c]);
        return v == c ? W(0) : distance_[depth_[c]][v];
    }

    // v から分解木の根へ順に (重心, 元の木での距離, v 側の子重心) を渡す。
    template <class F>
    void for_each_ancestor(int v, F&& visit) const {
        check_vertex(v);
        assert(with_distances_);
        visit(v, W(0), -1);
        for (int child = v; parent_[child] != -1; ) {
            int c = parent_[child];
            visit(c, distance_[depth_[c]][v], child);
            child = c;
        }
    }

    // 分解木の LCA は元の木の u-v パス上にある。
    int lca(int u, int v) const {
        check_vertex(u);
        check_vertex(v);
        while (depth_[u] > depth_[v]) u = parent_[u];
        while (depth_[v] > depth_[u]) v = parent_[v];
        while (u != v) {
            u = parent_[u];
            v = parent_[v];
        }
        return u;
    }
    W distance(int u, int v) const {
        int c = lca(u, v);
        return distance_to_ancestor(u, c) + distance_to_ancestor(v, c);
    }
};

#endif // CentroidDecomposition_HPP
