#ifndef MKREEM_TREE_IMOS_HPP
#define MKREEM_TREE_IMOS_HPP

#include "LCA.hpp"
#include "../DataStructure/detail/Periodic.hpp"
#include <algorithm>
#include <cassert>
#include <type_traits>
#include <utility>
#include <vector>

// build 済みの木を借用する。T は経路に足す値、W は木の辺の重み。
template<class T = long long, class W = int>
class TreeImos {
    static_assert(!std::is_same_v<T, bool>, "TreeImos needs an additive group");
    // 整数では最終結果が T に収まっても、両端の和や差分は範囲を超えうる。
    using U = range1d_detail::Value<T>;
    const Tree<W>& tree_;
    StaticLCA<W> lca_;
    std::vector<U> ends_, tops_;
    bool star_, ordered_, numbered_path_;

    int common_ancestor(int u, int v) const {
        if (star_) return u == v ? u : tree_.get_root();
        return lca_.lca(u, v);
    }

    // 部分木内にある端点の個数から、両端とも部分木内の経路の分を引く。
    // 片端だけが残る経路がちょうど親辺を通る。
    std::vector<T> accumulate_edges() const {
        std::vector<T> values(size());
        if (numbered_path_) {
            // 浅い端点は LCA と一致する。深い端点の加算と浅い端点の減算だけでよい。
            U sum{};
            for (int i = size() - 1; i > 0; --i) {
                sum += ends_[i];
                sum -= tops_[i];
                values[i] = T(sum);
            }
            return values;
        }
        for (int v = 0; v < size(); ++v) {
            U x = ends_[v];
            x -= tops_[v];
            x -= tops_[v];
            values[v] = T(x);
        }
        if (!star_) {
            // 親番号 < 子番号なら連続アクセス、そうでなければ DFS 順の逆で集計。
            const auto& order = tree_.get_order();
            for (int i = size() - 1; i > 0; --i) {
                int v = ordered_ ? i : order[i], p = tree_.get_parent(v);
                U x(values[p]);
                x += U(values[v]);
                values[p] = T(x);
            }
        }
        values[tree_.get_root()] = T{};
        return values;
    }

    // v を通る経路は、親辺を通るものと LCA が v のものに分かれる。
    void include_tops(std::vector<T>& values) const {
        for (int v = 0; v < size(); ++v) {
            U x(values[v]);
            x += tops_[v];
            values[v] = T(x);
        }
    }

    std::vector<T> to_edge_ids(const std::vector<T>& values) const {
        std::vector<T> edges(size() - 1);
        if (star_) {
            for (const auto& e : tree_[tree_.get_root()]) edges[e.id] = values[e.to];
            return edges;
        }
        // 子から親辺を 1 本ずつ引く代わりに、親ごとに隣接リストをまとめて読む。
        for (int v = 0; v < size(); ++v) {
#if defined(__GNUC__) || defined(__clang__)
            constexpr int ahead = 24;
            if (v < size() - ahead) __builtin_prefetch(tree_[v + ahead].data());
#endif
            if (tree_.get_size(v) == 1) continue;
            int p = tree_.get_parent(v);
            for (const auto& e : tree_[v]) {
                if (e.to != p) edges[e.id] = values[e.to];
            }
        }
        return edges;
    }

public:
    explicit TreeImos(const Tree<W>& tree)
        : tree_(tree), lca_(tree), ends_(tree.size()), tops_(tree.size()),
          star_(tree.get_degree(tree.get_root()) == tree.size() - 1),
          ordered_(!star_ && tree.get_root() == 0) {
        assert(tree.edge_count() == size() - 1);
        for (int v = 1; ordered_ && v < size(); ++v) ordered_ = tree.get_parent(v) < v;
        // 全辺で番号が増え、深さ N-1 まであれば、根から順に 0,1,...,N-1 の鎖。
        numbered_path_ = ordered_ && tree.get_depth(size() - 1) == size() - 1;
    }
    TreeImos(const Tree<W>&&) = delete;

    int size() const { return tree_.size(); }
    void clear() {
        std::fill(ends_.begin(), ends_.end(), U{});
        std::fill(tops_.begin(), tops_.end(), U{});
    }

    // w は構築時の根での LCA。既知のときは RMQ を省ける。
    void add_path_with_lca(int u, int v, int w, T x = T(1)) {
        assert(0 <= u && u < size() && 0 <= v && v < size() && 0 <= w && w < size());
        if (numbered_path_) {
            ends_[std::max(u, v)] += U(x);
        } else {
            ends_[u] += U(x);
            ends_[v] += U(x);
        }
        tops_[w] += U(x);
    }

    void add_path(int u, int v, T x = T(1)) {
        assert(0 <= u && u < size() && 0 <= v && v < size());
        if (numbered_path_) {
            ends_[std::max(u, v)] += U(x);
            tops_[std::min(u, v)] += U(x);
        } else {
            ends_[u] += U(x);
            ends_[v] += U(x);
            tops_[common_ancestor(u, v)] += U(x);
        }
    }

    // 連続する各 2 点に add_path。中継点は前後の経路で 1 回ずつ数える。
    void add_walk(const std::vector<int>& vs, T x = T(1)) {
        if (vs.size() < 2) return;
        if (numbered_path_) {
            for (std::size_t i = 1; i < vs.size(); ++i) add_path(vs[i - 1], vs[i], x);
            return;
        }
        U twice(x);
        twice += U(x);
        int u = vs.front();
        assert(0 <= u && u < size());
        ends_[u] += U(x);
        for (std::size_t i = 1; i < vs.size(); ++i) {
            int v = vs[i];
            assert(0 <= v && v < size());
            ends_[v] += (i + 1 == vs.size() ? U(x) : twice);
            tops_[common_ancestor(u, v)] += U(x);
            u = v;
        }
    }

    // 元の差分を残す。辺は追加順の ID、by_child は親辺を子の番号で引く（根は 0）。
    std::vector<T> vertex_values() const {
        auto values = accumulate_edges();
        include_tops(values);
        return values;
    }
    std::vector<T> edge_values() const { return to_edge_ids(accumulate_edges()); }
    std::vector<T> edge_values_by_child() const { return accumulate_edges(); }
    std::pair<std::vector<T>, std::vector<T>> build() const {
        auto values = accumulate_edges();
        auto edges = to_edge_ids(values);
        include_tops(values);
        return {std::move(values), std::move(edges)};
    }
};

#endif // MKREEM_TREE_IMOS_HPP
