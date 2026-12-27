#ifndef EulerTourIndex_HPP
#define EulerTourIndex_HPP

#include <algorithm>
#include <cassert>
#include <limits>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>
#include "Tree.hpp"

namespace euler_tour_detail {
template <class S>
void check_size(const std::vector<S>& values, int n) {
    if (values.size() != static_cast<std::size_t>(n))
        throw std::invalid_argument("EulerTour: value count mismatch");
}
} // namespace euler_tour_detail

// 既定では隣接リスト順を保つ。HeavyFirst では部分木と経路で同じ添字を使う。
class EulerTourIndex {
public:
    enum class Order { Adjacency, HeavyFirst };

private:
    int n_, root_;
    std::vector<int> tin_, tout_, order_, depth_, parent_, edge_, child_, edge_pos_;
    struct ChainInfo { int head, pos; };
    std::vector<ChainInfo> info_;
    std::vector<int> chain_;

    void check_vertex(int v) const { assert(0 <= v && v < n_); (void)v; }

    void attach(int v, int p, int id) {
        if (v < 0 || v >= n_ || parent_[v] != -2 ||
            id < 0 || id >= n_ - 1 || child_[id] != -1)
            throw std::invalid_argument("EulerTour: invalid tree or edge id");
        parent_[v] = p;
        depth_[v] = depth_[p] + 1;
        edge_[v] = id;
        child_[id] = v;
    }

    template <class W>
    void traverse(const Tree<W>& tree) {
        parent_[root_] = -1;
        if (tree.get_depth(root_) == 0) {
            order_ = tree.get_order();
            if (int(order_.size()) != n_)
                throw std::invalid_argument("EulerTour: disconnected tree");
            for (int v : order_) {
                auto bounds = tree.get_subtree_range(v);
                tin_[v] = bounds.first;
                tout_[v] = bounds.second;
                if (v != root_) attach(v, tree.get_parent(v), tree.get_parent_edge(v)->id);
            }
            return;
        }
        // build() が重みの加算を必要とするため、未構築の木は独自に反復 DFS。
        order_.reserve(n_);
        std::vector<int> stack;
        stack.reserve(n_);
        stack.push_back(root_);
        while (!stack.empty()) {
            int v = stack.back();
            stack.pop_back();
            tin_[v] = int(order_.size());
            order_.push_back(v);
            const auto& adj = tree[v];
            for (auto it = adj.rbegin(); it != adj.rend(); ++it) {
                if (it->to == parent_[v] && it->id == edge_[v]) continue;
                attach(it->to, v, it->id);
                stack.push_back(it->to);
            }
        }
        if (int(order_.size()) != n_)
            throw std::invalid_argument("EulerTour: disconnected tree");
        std::fill(tout_.begin(), tout_.end(), 1);
        for (int t = n_ - 1; t > 0; --t) {
            int v = order_[t];
            tout_[parent_[v]] += tout_[v];
            tout_[v] += t;
        }
    }

    void decompose(Order order) {
        std::vector<int> heavy(n_, -1);
        for (int t = 1; t < n_; ++t) {
            int v = order_[t];
            int& h = heavy[parent_[v]];
            if (h == -1 || subtree_size(h) < subtree_size(v)) h = v;
        }
        if (order == Order::HeavyFirst) {
            // 親から先に新しい先頭を決める。重い子の分を予約し、軽い子は
            // 元の順に詰める。tout_ は割当中の次の空き位置で、最後は部分木の右端。
            for (int v : order_) {
                int p = parent_[v];
                if (v == root_) {
                    info_[v] = {v, 0};
                } else if (heavy[p] == v) {
                    info_[v] = {info_[p].head, tin_[p] + 1};
                } else {
                    info_[v] = {v, tout_[p]};
                    tout_[p] += subtree_size(v);
                }
                tin_[v] = info_[v].pos;
                tout_[v] = tin_[v] + 1 + (heavy[v] == -1 ? 0 : subtree_size(heavy[v]));
                chain_[tin_[v]] = v;
            }
            order_ = chain_;
            return;
        }
        // 先頭の DFS 順に各 heavy path を連続して置く。
        // 異なるパスでは、pos が後の側の先頭は他方の頂点の祖先にならない。
        int k = 0;
        for (int h : order_) {
            if (h != root_ && heavy[parent_[h]] == h) continue;
            for (int v = h; v != -1; v = heavy[v]) {
                info_[v] = {h, k};
                chain_[k++] = v;
            }
        }
    }

    // u 側を直ちに処理し、v 側の区間だけをスタックに積む。
    // 軽辺を下ると部分木の大きさは半分以下になる。
    template <bool EarlyExit, class F>
    int scan_path(int u, int v, bool edges, F&& scan) const {
        check_vertex(u);
        check_vertex(v);
        struct Interval { int l, r; };
        Interval pending[std::numeric_limits<int>::digits];
        int count = 0;
        auto a = info_[u], b = info_[v];
        while (a.head != b.head) {
            // 全列挙では先頭の深さを引かずに済む。途中で打ち切る検索では
            // u 側が深いときに v 側を先に積み切らないよう、深さを優先する。
            if (EarlyExit ? depth_[a.head] >= depth_[b.head] : a.pos > b.pos) {
                int at = scan(info_[a.head].pos, a.pos + 1, true);
                if (at != -1) return at;
                a = info_[parent_[a.head]];
            } else {
                pending[count++] = {info_[b.head].pos, b.pos + 1};
                b = info_[parent_[b.head]];
            }
        }
        const bool rev = a.pos > b.pos;
        int l = std::min(a.pos, b.pos) + int(edges);
        int r = std::max(a.pos, b.pos) + 1;
        if (l < r) {
            int at = scan(l, r, rev);
            if (at != -1) return at;
        }
        while (count) {
            auto range = pending[--count];
            int at = scan(range.l, range.r, false);
            if (at != -1) return at;
        }
        return -1;
    }

public:
    template <class W>
    explicit EulerTourIndex(const Tree<W>& tree, Order order = Order::Adjacency)
        : n_(tree.size()), root_(tree.get_root()) {
        if (n_ < 1 || root_ < 0 || root_ >= n_)
            throw std::invalid_argument("EulerTour: invalid root");
        if (n_ > std::numeric_limits<int>::max() / 2)
            throw std::length_error("EulerTour: too many vertices");
        tin_.resize(n_);
        tout_.resize(n_);
        depth_.resize(n_);
        parent_.assign(n_, -2);
        edge_.assign(n_, -1);
        child_.assign(n_ - 1, -1);
        traverse(tree);
        info_.resize(n_);
        chain_.resize(n_);
        decompose(order);
        edge_pos_.resize(n_ - 1);
        for (int i = 0; i < n_ - 1; ++i) edge_pos_[i] = tin_[child_[i]];
    }

    int size() const { return n_; }
    int get_root() const { return root_; }
    int in(int v) const { check_vertex(v); return tin_[v]; }
    int out(int v) const { check_vertex(v); return tout_[v]; }
    int depth(int v) const { check_vertex(v); return depth_[v]; }
    int parent(int v) const { check_vertex(v); return parent_[v]; }
    int enter(int v) const { return 2 * in(v) - depth(v); }
    int leave(int v) const { return 2 * out(v) - depth(v) - 1; }
    int vertex_at(int t) const { assert(0 <= t && t < n_); return order_[t]; }
    int vertex_to_edge(int v) const { check_vertex(v); return edge_[v]; }
    int edge_to_vertex(int i) const { assert(0 <= i && i < n_ - 1); return child_[i]; }
    int edge_pos(int i) const { assert(0 <= i && i < n_ - 1); return edge_pos_[i]; }
    std::pair<int, int> subtree_range(int v) const { return {in(v), out(v)}; }
    int subtree_size(int v) const { return out(v) - in(v); }
    bool is_ancestor(int u, int v) const { return in(u) <= in(v) && in(v) < out(u); }
    int chain_head(int v) const { check_vertex(v); return info_[v].head; }
    int chain_pos(int v) const { check_vertex(v); return info_[v].pos; }

    int chain_vertex_at(int i) const { assert(0 <= i && i < n_); return chain_[i]; }
    int chain_edge_pos(int i) const { return info_[edge_to_vertex(i)].pos; }

    // chain_pos 順の [l,r) を u から v へ列挙。rev なら r-1 から l へたどる。
    // 辺は子の位置に置き、LCA 自身の位置を除く。HeavyFirst のとき in 順と一致。
    template <class F>
    void for_each_path(int u, int v, bool edges, F&& visit) const {
        scan_path<false>(u, v, edges, [&](int l, int r, bool rev) {
            if constexpr (std::is_invocable_v<F&, int, int, bool>) visit(l, r, rev);
            else visit(l, r);
            return -1;
        });
    }

    template <class F>
    void for_each_path(int u, int v, F&& visit) const {
        for_each_path(u, v, false, std::forward<F>(visit));
    }

    // search(l,r,rev) は見つかった chain_pos または -1 を返す。
    // 最初の成功時に停止し、元の頂点 ID（edges なら辺 ID）に戻す。
    template <class F>
    int find_first_on_path(int u, int v, bool edges, F&& search) const {
        int pos = scan_path<true>(u, v, edges, [&](int l, int r, bool rev) {
            int at = search(l, r, rev);
            assert(at == -1 || (l <= at && at < r));
            return at;
        });
        if (pos == -1) return -1;
        return edges ? edge_[chain_[pos]] : chain_[pos];
    }

    int lca(int u, int v) const {
        check_vertex(u);
        check_vertex(v);
        auto a = info_[u], b = info_[v];
        while (a.head != b.head) {
            if (a.pos > b.pos) {
                u = parent_[a.head];
                a = info_[u];
            } else {
                v = parent_[b.head];
                b = info_[v];
            }
        }
        return a.pos < b.pos ? u : v;
    }

    int kth_ancestor(int v, int k) const {
        check_vertex(v);
        if (k < 0 || k > depth_[v]) return -1;
        int d = depth_[v] - k;
        while (depth_[info_[v].head] > d) v = parent_[info_[v].head];
        return chain_[info_[v].pos - (depth_[v] - d)];
    }

    int jump(int u, int v, int k) const {
        int a = lca(u, v);
        int up = depth_[u] - depth_[a], down = depth_[v] - depth_[a];
        if (k < 0 || k > up + down) return -1;
        return k <= up ? kth_ancestor(u, k) : kth_ancestor(v, up + down - k);
    }

    // 辺は子頂点に対応させる。補集合では境界をまたぐ 1 辺も取り除く。
    template <class F>
    void for_outside(int v, bool edges, F&& visit) const {
        if (int(edges) < in(v)) visit(int(edges), in(v));
        if (out(v) < n_) visit(out(v), n_);
    }

    template <class F>
    void for_subtree(int v, int r, bool edges, F&& visit) const {
        check_vertex(v);
        check_vertex(r);
        if (v == r) {
            if (int(edges) < n_) visit(int(edges), n_);
        } else if (!is_ancestor(v, r)) {
            if (in(v) + int(edges) < out(v)) visit(in(v) + int(edges), out(v));
        } else {
            int c = kth_ancestor(r, depth_[r] - depth_[v] - 1);
            for_outside(c, edges, visit);
        }
    }
};

using HeavyLightDecomposition = EulerTourIndex;

namespace euler_tour_detail {
template <class S, auto e, class W>
std::vector<S> edge_values(const Tree<W>& tree, const EulerTourIndex& index) {
    std::vector<S> a;
    if constexpr (!std::is_constructible_v<S, const W&>) {
        a.assign(tree.size() - 1, e());
    } else if (tree.get_depth(tree.get_root()) == 0) {
        a.reserve(tree.size() - 1);
        for (int i = 0; i < tree.size() - 1; ++i)
            a.emplace_back(tree.get_parent_edge(index.edge_to_vertex(i))->cost);
    } else {
        a.reserve(tree.size() - 1);
        std::vector<const W*> weights(tree.size() - 1);
        for (int v = 0; v < tree.size(); ++v)
            for (const auto& edge : tree[v]) {
                if (edge.id < 0 || edge.id >= tree.size() - 1)
                    throw std::invalid_argument("EulerTour: invalid edge id");
                if (index.edge_to_vertex(edge.id) == edge.to) weights[edge.id] = &edge.cost;
            }
        for (auto w : weights) a.emplace_back(*w);
    }
    return a;
}
} // namespace euler_tour_detail

#endif // EulerTourIndex_HPP
