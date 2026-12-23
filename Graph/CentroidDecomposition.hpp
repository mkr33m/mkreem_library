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

    struct Scratch {
        std::vector<int> order, prev, size;
        explicit Scratch(int n) : prev(n, -2), size(n) { order.reserve(n); }
    };

    // 成分を列挙するついでに直上の重心からの距離を求める。
    // 再帰は重心を取り除いた後だけなので、パスでも深さは O(log N)。
    void split(const Tree<W>& tree, Scratch& s, int start, int p, int d, W cost) {
        W* dist = nullptr;
        if (with_distances_ && d > 0) {
            if (int(distance_.size()) < d) distance_.emplace_back(size());
            dist = distance_[d - 1].data();
            dist[start] = cost;
        }
        s.order.clear();
        s.order.push_back(start);
        s.prev[start] = -1;
        for (int i = 0; i < int(s.order.size()); ++i) {
            int v = s.order[i];
            s.size[v] = 1;
            for (const auto& e : tree[v]) {
                int u = e.to;
                if (u == s.prev[v] || depth_[u] >= 0) continue;
                if (d == 0 && s.prev[u] != -2)
                    throw std::invalid_argument("CentroidDecomposition: cycle");
                s.prev[u] = v;
                s.order.push_back(u);
                if (dist) dist[u] = dist[v] + e.cost;
            }
        }
        int total = int(s.order.size());
        if (d == 0 && total != size())
            throw std::invalid_argument("CentroidDecomposition: disconnected tree");
        // 逆順で最初にサイズが半分を超える頂点なら、どの子も半分以下。
        int c = start;
        for (int i = total - 1; i > 0; --i) {
            int v = s.order[i];
            if (s.size[v] > total / 2) {
                c = v;
                break;
            }
            s.size[s.prev[v]] += s.size[v];
        }
        parent_[c] = p;
        depth_[c] = d;
        size_[c] = total;
        pos_[c] = int(order_.size());
        order_.push_back(c);
        if (total == 1) return;
        for (const auto& e : tree[c]) {
            if (depth_[e.to] < 0) split(tree, s, e.to, c, d + 1, e.cost);
        }
    }

    void check_vertex(int v) const { assert(0 <= v && v < size()); (void)v; }

public:
    explicit CentroidDecomposition(const Tree<W>& tree, bool with_distances = true)
        : parent_(tree.size()), depth_(tree.size(), -1), size_(tree.size()), pos_(tree.size()),
          with_distances_(with_distances) {
        if (!size()) return;
        long long arcs = 0;
        for (int i = 0; i < size(); ++i) arcs += tree.get_degree(i);
        if (tree.edge_count() != size() - 1 || arcs != 2LL * (size() - 1))
            throw std::invalid_argument("CentroidDecomposition: expected an undirected tree");
        order_.reserve(size());
        Scratch s(size());
        split(tree, s, 0, -1, 0, W(0));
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
