#ifndef VirtualTree_HPP
#define VirtualTree_HPP

#include <algorithm>
#include <cassert>
#include <vector>
#include "EulerTourIndex.hpp"

// 指定頂点とその LCA だけを残す。頂点番号は元の DFS 順に振り直す。
class VirtualTree {
    struct Pending {
        int v, child;
        bool selected;
    };
    std::vector<int> keys_;
    std::vector<Pending> path_;

    // 右の子から後行順に確定する。親が確定するまで parent を兄弟リストに流用。
    int finish(int sibling) {
        auto node = path_.back();
        path_.pop_back();
        int id = int(vertex.size());
        for (int i = node.child; i != -1; ) {
            int next = parent[i];
            parent[i] = id;
            i = next;
        }
        vertex.push_back(node.v);
        parent.push_back(sibling);
        marked.push_back(node.selected);
        return id;
    }

    void pop_child() {
        int child = finish(path_[path_.size() - 2].child);
        path_.back().child = child;
    }

public:
    std::vector<int> vertex, parent, length;
    std::vector<unsigned char> marked;

    VirtualTree() = default;
    VirtualTree(const EulerTourIndex& index, const std::vector<int>& vertices) {
        build(index, vertices);
    }

    int size() const { return int(vertex.size()); }
    bool empty() const { return vertex.empty(); }

    void build(const EulerTourIndex& index, const std::vector<int>& vertices) {
        keys_ = vertices;
        vertex.clear();
        parent.clear();
        marked.clear();
        length.clear();
        if (keys_.empty()) return;
        auto earlier = [&](int a, int b) { return index.in(a) < index.in(b); };
        if (!std::is_sorted(keys_.begin(), keys_.end(), earlier))
            std::sort(keys_.begin(), keys_.end(), earlier);
        keys_.erase(std::unique(keys_.begin(), keys_.end()), keys_.end());
        int k = int(keys_.size());
        int limit = int(std::min<long long>(index.size(), 2LL * k - 1));
        vertex.reserve(limit);
        parent.reserve(limit);
        marked.reserve(limit);
        path_.reserve(limit);

        // 逆 DFS 順に挿入し、前の頂点との LCA より下を確定する。
        // LCA を加えた後の再ソートは要らず、各頂点は 1 回だけ積み降ろす。
        path_.push_back({keys_.back(), -1, true});
        for (int i = k - 2; i >= 0; --i) {
            int v = keys_[i], last = keys_[i + 1];
            int a = index.is_ancestor(v, last) ? v : index.lca(v, last);
            int d = index.depth(a);
            while (path_.size() >= 2 && index.depth(path_[path_.size() - 2].v) >= d)
                pop_child();
            if (path_.back().v != a) {
                int child = finish(-1);
                path_.push_back({a, child, false});
            }
            if (a == v) path_.back().selected = true;
            else path_.push_back({v, -1, true});
        }
        while (path_.size() > 1) pop_child();
        finish(-1);

        std::reverse(vertex.begin(), vertex.end());
        std::reverse(parent.begin(), parent.end());
        std::reverse(marked.begin(), marked.end());
        length.resize(size());
        length[0] = 0;
        for (int i = 1; i < size(); ++i) {
            parent[i] = size() - 1 - parent[i];
            length[i] = index.depth(vertex[i]) - index.depth(vertex[parent[i]]);
        }
    }

    // 同じ根で build() 済みの木を使う。根では 0 を返す。
    template <class W>
    W edge_weight(const Tree<W>& tree, int i) const {
        assert(0 <= i && i < size() && tree.get_depth(tree.get_root()) == 0);
        if (i == 0) return W(0);
        return tree.get_weighted_depth(vertex[i]) - tree.get_weighted_depth(vertex[parent[i]]);
    }
};

#endif // VirtualTree_HPP
