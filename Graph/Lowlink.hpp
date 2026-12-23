#ifndef Lowlink_HPP
#define Lowlink_HPP

#include <algorithm>
#include <cassert>
#include <vector>
#include "Graph.hpp"

// 無向グラフ用。非連結・多重辺・自己ループを許す。再帰を使わず O(N+M)。
class Lowlink {
    std::vector<int> ord_, low_, component_;
    std::vector<bool> bridge_, cut_;
    std::vector<int> bridges_, cuts_, parent_component_;
    int count_ = 0;

public:
    template <class T>
    explicit Lowlink(const Graph<T>& graph)
        : ord_(graph.size(), -1), low_(graph.size()), component_(graph.size()),
          bridge_(graph.edge_count()), cut_(graph.size()) {
        struct Frame {
            int v;
            std::size_t next;
        };
        const int n = graph.size();
        std::vector<Frame> stack;
        std::vector<int> order, parent(n, -1), edge(n, -1);
        stack.reserve(n);
        order.reserve(n);
        auto visit = [&](int v) {
            ord_[v] = low_[v] = static_cast<int>(order.size());
            order.push_back(v);
            stack.push_back({v, 0});
        };

        for (int root = 0; root < n; ++root) {
            if (ord_[root] != -1) continue;
            int children = 0;
            visit(root);
            while (!stack.empty()) {
                int u = stack.back().v;
                auto& next = stack.back().next;
                if (next < graph[u].size()) {
                    const auto& e = graph[u][next++];
                    // 親への多重辺は、入ってきた辺以外は後退辺として扱う。
                    if (e.id == edge[u]) continue;
                    int v = e.to;
                    if (ord_[v] < 0) {
                        if (u == root) ++children;
                        parent[v] = u;
                        edge[v] = e.id;
                        visit(v);
                    } else {
                        low_[u] = std::min(low_[u], ord_[v]);
                    }
                } else {
                    stack.pop_back();
                    if (u == root) continue;
                    int p = parent[u];
                    low_[p] = std::min(low_[p], low_[u]);
                    if (low_[u] > ord_[p]) bridge_[edge[u]] = true;
                    if (p != root && low_[u] >= ord_[p]) cut_[p] = true;
                }
            }
            cut_[root] = children > 1;
        }

        // DFS 木を親からたどり、橋を通るたびに新しい二重辺連結成分を開始する。
        for (int v : order) {
            int p = parent[v];
            if (p == -1 || bridge_[edge[v]]) {
                component_[v] = count_++;
                parent_component_.push_back(p == -1 ? -1 : component_[p]);
                if (p != -1) bridges_.push_back(edge[v]);
            } else {
                component_[v] = component_[p];
            }
        }
        for (int v = 0; v < n; ++v)
            if (cut_[v]) cuts_.push_back(v);
    }

    int ord(int v) const { return ord_[v]; }
    int low(int v) const { return low_[v]; }
    bool is_bridge(int id) const { return bridge_[id]; }
    bool is_articulation(int v) const { return cut_[v]; }
    const std::vector<int>& bridge_ids() const { return bridges_; }
    const std::vector<int>& articulation_points() const { return cuts_; }
    int component_count() const { return count_; }
    int component(int v) const { return component_[v]; }
    const std::vector<int>& component_ids() const { return component_; }

    std::vector<std::vector<int>> two_edge_connected_components() const {
        std::vector<std::vector<int>> groups(count_);
        for (int v = 0; v < static_cast<int>(component_.size()); ++v)
            groups[component_[v]].push_back(v);
        return groups;
    }

    // 森の辺 i は元グラフの bridge_ids()[i] に対応する。重みは 1。
    Graph<int> bridge_forest() const {
        Graph<int> forest(count_);
        for (int i = 0; i < count_; ++i)
            if (parent_component_[i] != -1) forest.add_edge(parent_component_[i], i);
        return forest;
    }
};

#endif // Lowlink_HPP
