#ifndef BorderTree_HPP
#define BorderTree_HPP

#include "MP.hpp"
#include <algorithm>
#include <cassert>
#include <utility>
#include <vector>

// 頂点 i は長さ i の接頭辞。正の真の border は根と自分を除く祖先。
class BorderTree {
    std::vector<int> parent_, depth_, in_, out_, head_, order_;

    // 親の番号は子より小さい。隣接リストも再帰も使わずに heavy-first DFS 順を作る。
    void build() {
        const int n = size();
        depth_.resize(n);
        in_.resize(n);
        out_.assign(n, 1);
        head_.resize(n);
        order_.resize(n);
        // out_ は部分木サイズ、order_ は一時的に最大の子を記録する。
        for (int v = n - 1; v > 0; --v) {
            int p = parent_[v], &heavy = order_[p];
            if (heavy == 0 || out_[heavy] < out_[v]) heavy = v;
            out_[p] += out_[v];
        }
        for (int v = 1; v < n; ++v) {
            const int p = parent_[v];
            depth_[v] = depth_[p] + 1;
            if (order_[p] == v) {
                head_[v] = head_[p];
                in_[v] = in_[p] + 1;
            } else {
                // 軽い子は親の区間の右端から順に割り当てる。
                head_[v] = v;
                out_[p] -= out_[v];
                in_[v] = in_[p] + out_[p];
            }
        }
        for (int v = n - 1; v > 0; --v) {
            if (head_[v] == v) out_[parent_[v]] += out_[v];
            out_[v] += in_[v];
            order_[in_[v]] = v;
        }
        order_[0] = 0;
    }

    // 1 <= x <= v。自身を含む祖先で長さ x 以上の最短のものを返す。
    int shortest_ancestor_geq(int v, int x) const {
        while (parent_[v] >= x) {
            // 最小周期 p。長さ p 以上の祖先は v, v-p, v-2p, ... に限る。
            // 他にあれば先頭 p 文字が非自明な巡回シフトで一致し、周期を短くできる。
            const int u = parent_[v], p = v - u;
            if (p <= x) return x + (v - x) % p;
            // u < p なら親へ。それ以外は p 以上の最短の祖先まで飛ぶ。
            // v = kp+r (k >= 2) なら p+r <= 2v/3 なので、いずれも対数回で済む。
            v = u < p ? u : p + v % p;
        }
        return v;
    }

public:
    template<class S>
    explicit BorderTree(const S& s) : parent_(MP(s)) { build(); }

    int size() const { return int(parent_.size()); }
    int parent(int i) const { assert(0 <= i && i < size()); return parent_[i]; }
    int depth(int i) const { assert(0 <= i && i < size()); return depth_[i]; }
    std::pair<int, int> subtree_range(int i) const {
        assert(0 <= i && i < size());
        return {in_[i], out_[i]};
    }
    std::vector<std::vector<int>> failure_tree() const {
        std::vector<std::vector<int>> tree(size());
        for (int v = 1; v < size(); ++v) tree[parent_[v]].push_back(v);
        return tree;
    }

    int border_count(int i) const { return i == 0 ? 0 : depth(i) - 1; }
    bool is_border(int i, int k) const {
        assert(0 <= i && i < size());
        return 0 < k && k < i && in_[k] < in_[i] && in_[i] < out_[k];
    }

    // 長い順に 0 始まり。該当する長さがなければ 0。
    int kth_border(int i, int k) const {
        if (k < 0 || k >= border_count(i)) return 0;
        const int d = depth_[i] - k - 1;
        while (depth_[head_[i]] > d) i = parent_[head_[i]];
        return order_[in_[i] - (depth_[i] - d)];
    }
    int max_border_leq(int i, int x) const {
        if (i == 0 || x <= 0) return 0;
        const int v = parent(i);
        if (v <= x) return v;
        // x を超える最短の border の親が答え。
        return parent_[shortest_ancestor_geq(v, x + 1)];
    }
    int min_border_geq(int i, int x) const {
        if (i == 0) return 0;
        const int v = parent(i);
        if (v == 0 || v < x) return 0;
        return shortest_ancestor_geq(v, std::max(x, 1));
    }

    // lca は自身も含む。common_border は両方の真の border に限定する。
    int lca(int i, int j) const {
        assert(0 <= i && i < size() && 0 <= j && j < size());
        while (head_[i] != head_[j]) {
            if (depth_[head_[i]] < depth_[head_[j]]) std::swap(i, j);
            i = parent_[head_[i]];
        }
        return std::min(i, j);
    }
    int common_border(int i, int j) const {
        return i == 0 || j == 0 ? 0 : lca(parent(i), parent(j));
    }
    int common_border_count(int i, int j) const { return depth_[common_border(i, j)]; }
};

#endif // BorderTree_HPP
