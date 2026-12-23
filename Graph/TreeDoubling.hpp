#ifndef TreeDoubling_HPP
#define TreeDoubling_HPP

#include "Tree.hpp"
#include "../Algorithm/Doubling.hpp"
#include <type_traits>

// Works on an already-built rooted Tree<T>. Aggregation is optional.
template<class S = void, auto op = nullptr, auto e = nullptr, class T = int>
class TreeDoubling {
    static constexpr bool weighted = !std::is_void_v<S>;
    using Value = std::conditional_t<weighted, S, int>;
    using K = std::uint64_t;
    Doubling<S, op, e> up_;
    // Reverse-order values use the very same ancestor table as up_.
    std::vector<std::vector<Value>> down_;
    std::vector<int> depth_;
    std::vector<std::pair<int, int>> subtree_;
    int max_depth_ = 0;
    std::vector<T> wdepth_;
    bool vertex_values_ = true, nonnegative_ = true;

    std::vector<int> initialize(const Tree<T>& tree) {
        const int n = tree.size();
        depth_.resize(n);
        subtree_.resize(n);
        wdepth_.resize(n);
        std::vector<int> p(n);
        for (int v = 0; v < n; ++v) {
            p[v] = tree.get_parent(v);
            depth_[v] = tree.get_depth(v);
            doubling_detail::require(depth_[v] >= 0, "TreeDoubling: build the Tree first");
            wdepth_[v] = tree.get_weighted_depth(v);
        }
        for (int v = 0; v < n; ++v) {
            max_depth_ = std::max(max_depth_, depth_[v]);
            subtree_[v] = tree.get_subtree_range(v);
            if (p[v] != -1 && wdepth_[v] < wdepth_[p[v]]) nonnegative_ = false;
        }
        return p;
    }
    void check(int v) const {
        if (v < 0 || v >= size()) throw std::out_of_range("TreeDoubling vertex");
    }
    TreeDoubling(const Tree<T>& tree, const std::vector<Value>& up,
                 const std::vector<Value>& down, bool vertices)
        : vertex_values_(vertices) {
        auto p = initialize(tree);
        doubling_detail::require(up.size() == p.size() && down.size() == p.size(),
                                 "TreeDoubling: size mismatch");
        std::vector<Value> upward = up;
        down_.push_back(down);
        if (!vertices) {
            int root = tree.get_root();
            if (!p.empty()) {
                upward[root] = e();
                down_[0][root] = e();
            }
        }
        up_.build(p, upward, static_cast<K>(max_depth_) + (vertices ? 1 : 0));
        down_.reserve(up_.levels());
        for (int i = 1; i < up_.levels(); ++i) {
            std::vector<Value> row;
            row.reserve(p.size());
            for (int v = 0; v < size(); ++v) {
                int u = up_.next[i - 1][v];
                row.push_back(u == -1 ? down_[i - 1][v] : op(down_[i - 1][u], down_[i - 1][v]));
            }
            down_.push_back(std::move(row));
        }
    }

public:
    explicit TreeDoubling(const Tree<T>& tree) {
        static_assert(!weighted, "a value array is required");
        auto p = initialize(tree);
        up_.build(p, static_cast<K>(max_depth_));
    }
    TreeDoubling(const Tree<T>& tree, const std::vector<Value>& values)
        : TreeDoubling(tree, values, values, true) {}
    // up[v] labels v -> parent[v], down[v] labels parent[v] -> v; root unused.
    static TreeDoubling from_edges(const Tree<T>& tree, const std::vector<Value>& up,
                                  const std::vector<Value>& down) {
        return TreeDoubling(tree, up, down, false);
    }
    static TreeDoubling from_edges(const Tree<T>& tree, const std::vector<Value>& values) {
        return from_edges(tree, values, values);
    }
    int size() const { return static_cast<int>(depth_.size()); }
    int depth(int v) const { check(v); return depth_[v]; }
    int kth_ancestor(int v, K k) const {
        if (k > static_cast<K>(depth(v))) return -1;
        return up_.to(v, k);
    }
    int to(int v, K k) const { return kth_ancestor(v, k); }
    int jump(int v, K k) const { return kth_ancestor(v, k); }
    int lca(int u, int v) const {
        check(u);
        check(v);
        if (depth_[u] < depth_[v]) std::swap(u, v);
        u = kth_ancestor(u, depth_[u] - depth_[v]);
        if (u == v) return u;
        for (int b = doubling_detail::bit_width(depth_[v] - 1) - 1; b >= 0; --b) {
            int a = up_.next[b][u], z = up_.next[b][v];
            if (a != z) { u = a; v = z; }
        }
        return up_.next[0][u];
    }
    int dist(int u, int v) const {
        int w = lca(u, v);
        return (depth_[u] - depth_[w]) + (depth_[v] - depth_[w]);
    }
    T weighted_dist(int u, int v) const {
        int w = lca(u, v);
        return (wdepth_[u] - wdepth_[w]) + (wdepth_[v] - wdepth_[w]);
    }
    bool is_ancestor(int u, int v) const {
        check(u);
        check(v);
        return subtree_[u].first <= subtree_[v].first && subtree_[v].first < subtree_[u].second;
    }
    int jump(int u, int v, K k) const {
        int w = lca(u, v);
        K a = depth_[u] - depth_[w], b = depth_[v] - depth_[w];
        if (k > a + b) return -1;
        return k <= a ? kth_ancestor(u, k) : kth_ancestor(v, a + b - k);
    }
    Value ancestor_prod(int v, K k) const {
        K bound = static_cast<K>(depth(v)) + (vertex_values_ ? 1 : 0);
        if (k > bound) throw std::out_of_range("TreeDoubling ancestor product");
        return up_.prod(v, k);
    }
    Value ancestor_prod(int v, K l, K r) const {
        K bound = static_cast<K>(depth(v)) + (vertex_values_ ? 1 : 0);
        if (r > bound || l > r) throw std::out_of_range("TreeDoubling ancestor interval");
        return up_.prod(v, l, r);
    }
    std::pair<int, Value> ancestor_jump(int v, K k) const {
        K bound = static_cast<K>(depth(v)) + (vertex_values_ ? 1 : 0);
        if (k > bound) throw std::out_of_range("TreeDoubling ancestor product");
        return up_.jump(v, k);
    }
    Value path_prod(int u, int v) const {
        int w = lca(u, v);
        Value left = up_.prod(u, depth_[u] - depth_[w]);
        if (vertex_values_) left = op(left, up_.db[0][w]);
        Value right = e();
        for (K k = depth_[v] - depth_[w]; k; k &= k - 1) {
            int b = doubling_detail::low_bit(k);
            right = op(down_[b][v], right);
            v = up_.next[b][v];
        }
        return op(left, right);
    }
    // Consumes source values only, so the candidate ancestor itself is excluded.
    template<class Pred>
    K max_right(int v, Pred pred) const {
        return up_.max_right(v, pred, static_cast<K>(depth(v)));
    }
    template<class Pred>
    int max_right_ancestor(int v, Pred pred) const {
        return std::get<1>(up_.max_right_jump(v, pred, static_cast<K>(depth(v))));
    }
    // The farthest ancestor no more than budget above v (nonnegative edges).
    int weighted_ancestor(int v, const T& budget) const {
        check(v);
        doubling_detail::require(nonnegative_ && !(budget < T(0)),
                                 "TreeDoubling: nonnegative weights and budget required");
        int start = v;
        for (int b = doubling_detail::bit_width(depth_[v]) - 1; b >= 0; --b) {
            int u = up_.next[b][v];
            if (u != -1 && !(budget < wdepth_[start] - wdepth_[u])) v = u;
        }
        return v;
    }
};

#endif // TreeDoubling_HPP
