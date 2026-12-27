#ifndef LCA_HPP
#define LCA_HPP

#include <algorithm>
#include <cassert>
#include <utility>
#include <vector>
#include "./Tree.hpp"
#include "../DataStructure/StaticRMQ.hpp"

template <typename T>
struct LCA {
private:
    const Tree<T>& tree;
    int N, LOG;
    std::vector<std::vector<int>> par;

    int lift(int v, int k) const {
#if defined(__GNUC__) || defined(__clang__)
        for (; k; k &= k - 1) v = par[__builtin_ctz(unsigned(k))][v];
#else
        for (int i = 0; k; ++i, k >>= 1) {
            if (k & 1) v = par[i][v];
        }
#endif
        return v;
    }

public:
    LCA(const Tree<T>& tree) : tree(tree), N(tree.size()) {
        LOG = 1;
        int height = 0;
        for (int v = 0; v < N; ++v) height = std::max(height, tree.get_depth(v));
        while ((1LL << LOG) <= height) {
            LOG++;
        }
        par.assign(LOG, std::vector<int>(N, -1));
        for (int v = 0; v < N; v++) {
            par[0][v] = tree.get_parent(v);
        }
        for (int i = 1; i < LOG; i++) {
            for (int v = 0; v < N; v++) {
                if (par[i - 1][v] == -1) {
                    par[i][v] = -1;
                } else {
                    par[i][v] = par[i - 1][par[i - 1][v]];
                }
            }
        }
    }

    int lca(int u, int v) {
        if (tree.get_depth(u) < tree.get_depth(v)) {
            std::swap(u, v);
        }
        int diff = tree.get_depth(u) - tree.get_depth(v);
        u = lift(u, diff);
        if (u == v) {
            return u;
        }
        for (int i = LOG - 1; i >= 0; i--) {
            if (par[i][u] != par[i][v]) {
                u = par[i][u];
                v = par[i][v];
            }
        }
        return par[0][u];
    }
    /**
     * @brief r を根とみなしたときの u, v の最小共通祖先を返す
     */
    int lca(int u, int v, int r) {
        int uv = lca(u, v);
        int ur = lca(u, r);
        int vr = lca(v, r);
        // 元の根での 3 つの LCA のうち、最も深い頂点を選ぶ。
        if (uv == ur) {
            return vr;
        }
        if (uv == vr) {
            return ur;
        }
        return uv;
    }
    /**
     * @brief u, v, w の各組を結ぶ 3 つのパスに共通する頂点を返す
     */
    int median(int u, int v, int w) {
        return lca(u, v, w);
    }
    /**
     * @brief u, v 間の距離を返す
     */
    int get_dist(int u, int v) {
        int d = tree.get_depth(lca(u, v));
        return (tree.get_depth(u) - d) + (tree.get_depth(v) - d);
    }
    /**
     * @brief u, v 間の重み付き距離を返す
     */
    T get_weighted_dist(int u, int v) {
        T d = tree.get_weighted_depth(lca(u, v));
        return (tree.get_weighted_depth(u) - d) + (tree.get_weighted_depth(v) - d);
    }
    /**
     * @brief u, v 間に p があるかを判定する
     */
    bool is_on_path(int u, int v, int p) {
        if (p == u || p == v) return true;
        bool a = is_ancestor(p, u), b = is_ancestor(p, v);
        if (a != b) return true;
        if (!a || is_ancestor(u, v) || is_ancestor(v, u)) return false;
        // 両方とも p の真の子孫なら、別々の子部分木に属するかを判定する。
        int child = lift(u, tree.get_depth(u) - tree.get_depth(p) - 1);
        return !is_ancestor(child, v);
    }
    /**
     * @brief v の k 個上の祖先を返す
     */
    int kth_ancestor(int v, int k) {
        if (k < 0 || k > tree.get_depth(v)) {
            return -1;
        }
        return lift(v, k);
    }
    /**
     * @brief u が v の祖先かを判定する
     */
    bool is_ancestor(int u, int v) {
        auto [l, r] = tree.get_subtree_range(u);
        int i = tree.get_subtree_range(v).first;
        return l <= i && i < r;
    }
    /**
     * @brief u から v への単純パス上で、u から k 個進んだ頂点を返す
     * @remark k>dist(u,v) なら -1 を返す
     */
    int jump(int u, int v, int k) {
        assert(k >= 0);
        int w = lca(u, v);
        int du = tree.get_depth(u) - tree.get_depth(w);
        int dv = tree.get_depth(v) - tree.get_depth(w);
        int dist = du + dv;
        if (k > dist) {
            return -1;
        }
        if (k <= du) {
            return kth_ancestor(u, k);
        }
        return kth_ancestor(v, dist - k);
    }
    /**
     * @brief u から v への単純パス上の頂点を、両端を含めて順に返す
     */
    std::vector<int> get_path(int u, int v) {
        int w = lca(u, v);
        int du = tree.get_depth(u) - tree.get_depth(w);
        int dv = tree.get_depth(v) - tree.get_depth(w);
        std::vector<int> path(du + dv + 1);
        for (int i = 0; i < du; i++) {
            path[i] = u;
            u = par[0][u];
        }
        path[du] = w;
        for (int i = du + dv; i > du; i--) {
            path[i] = v;
            v = par[0][v];
        }
        return path;
    }
    /**
     * @brief 2 つのパスの共通部分の両端を u から v への順に返す
     * @remark 1 頂点 a のみなら {a, a}、共通部分がなければ {-1, -1} を返す
     */
    std::pair<int, int> path_intersection(int u, int v, int x, int y) {
        int a = median(u, v, x);
        int b = median(u, v, y);
        // 射影先が異なれば、x から y へのパスは a から b を通る。
        if (a == b) {
            if (!is_on_path(x, y, a)) {
                return {-1, -1};
            }
        } else if (get_dist(u, a) > get_dist(u, b)) {
            std::swap(a, b);
        }
        return {a, b};
    }
    /**
     * @brief r を根とみなしたときの v の部分木の頂点数を返す
     */
    int get_subtree_size(int v, int r) {
        if (v == r) {
            return N;
        }
        if (!is_ancestor(v, r)) {
            return tree.get_size(v);
        }
        // r が属する元の子部分木を除く。
        int child = kth_ancestor(r, tree.get_depth(r) - tree.get_depth(v) - 1);
        return N - tree.get_size(child);
    }
};

// 構築済みの木を参照し、ダブリング表を持たずに最小共通祖先を O(1) で求める。
template <typename T>
class StaticLCA {
    const Tree<T>& tree;
    StaticRMQ<int> rmq;
    enum class Shape { general, ordered, path, shallow };
    Shape shape = Shape::general;

public:
    explicit StaticLCA(const Tree<T>& tree) : tree(tree) {
        const auto& order = tree.get_order();
        int n = tree.size();
        assert(n > 0 && static_cast<int>(order.size()) == n);
        // 根が端のパスと、高さ 2 以下の木では表を作らずに判定できる。
        if (tree.get_depth(order.back()) == n - 1) {
            shape = Shape::path;
        } else if (std::all_of(order.begin(), order.end(), [&](int v) {
            return tree.get_depth(v) <= 2;
        })) {
            shape = Shape::shallow;
        } else {
            std::vector<int> parents(n - 1);
            bool ordered = true;
            for (int i = 1; i < n; ++i) {
                int v = order[i], p = tree.get_parent(v);
                parents[i - 1] = p;
                ordered &= p < v;
            }
            // 全辺で親番号 < 子番号なら、各部分木で根の番号が最小。DFS 順への変換は不要。
            if (ordered) {
                shape = Shape::ordered;
            } else {
                for (int& p : parents) p = tree.get_subtree_range(p).first;
            }
            rmq.build(std::move(parents));
        }
    }
    StaticLCA(const Tree<T>&&) = delete;

    int lca(int u, int v) const {
        assert(0 <= u && u < tree.size() && 0 <= v && v < tree.size());
        if (u == v) return u;
        if (shape == Shape::path) return tree.get_depth(u) < tree.get_depth(v) ? u : v;
        int pu = tree.get_parent(u), pv = tree.get_parent(v);
        if (pu == v || pu == pv) return pu;
        if (pv == u) return u;
        // 高さ 2 以下で、同一点・親子・兄弟のどれでもなければ根だけが共通祖先。
        if (shape == Shape::shallow) return tree.get_root();
        int l = tree.get_subtree_range(u).first;
        int r = tree.get_subtree_range(v).first;
        if (l > r) std::swap(l, r);
        // DFS 順 (l, r] の各頂点の親は LCA の部分木内にあり、
        // r 側の子部分木に入るときに LCA 自身が親として現れる。
        int a = rmq.prod(l, r);
        return shape == Shape::ordered ? a : tree.get_order()[a];
    }
};

#endif // LCA_HPP
