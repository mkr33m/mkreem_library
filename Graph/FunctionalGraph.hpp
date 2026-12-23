#ifndef FunctionalGraph_HPP
#define FunctionalGraph_HPP

#include "../Algorithm/Doubling.hpp"
#include <cstdint>
#include <vector>

namespace functional_graph_detail {
template<class S, auto op, auto e, auto inv> class Products;
}

class FunctionalGraph {
    template<class, auto, auto, auto> friend class functional_graph_detail::Products;

    struct Vertex {
        int id = -1, pos = 0, depth = 0;
        int in = 0, subtree = 1, head = -1;
    };
    std::vector<Vertex> info_;
    std::vector<int> p_, order_, counts_;
    std::vector<std::vector<int>> cycles_;

    void check(int v) const {
        if (v < 0 || v >= size()) throw std::out_of_range("FunctionalGraph vertex");
    }

    // k < depth(v). Each jump between heavy paths crosses a light edge.
    int ancestor(int v, int k) const {
        while (k) {
            const Vertex& a = info_[v];
            int len = a.in - info_[a.head].in + 1;
            if (k < len) return order_[a.in - k];
            v = p_[a.head];
            k -= len;
        }
        return v;
    }

public:
    using K = std::uint64_t;
    FunctionalGraph() = default;
    explicit FunctionalGraph(const std::vector<int>& p) { build(p); }

    void build(const std::vector<int>& p) {
        doubling_detail::validate(p, false);
        p_ = p;
        int n = size();
        info_.assign(n, Vertex{});
        order_.resize(n);
        counts_.clear();
        cycles_.clear();

        // Reuse in for the residual indegree and head for the heaviest child.
        // Only peeled vertices are linked into the incoming trees.
        std::vector<int> child(n, -1), sibling(n);
        for (int u : p_) ++info_[u].in;
        int removed = 0;
        for (int v = 0; v < n; ++v) if (!info_[v].in) order_[removed++] = v;
        for (int i = 0; i < removed; ++i) {
            int v = order_[i], u = p_[v];
            Vertex& a = info_[u];
            if (!--a.in) order_[removed++] = u;
            a.subtree += info_[v].subtree;
            if (a.head == -1 || info_[a.head].subtree < info_[v].subtree) a.head = v;
            sibling[v] = child[u];
            child[u] = v;
        }

        // Both cycles and heavy paths are contiguous in reverse visit order.
        int timer = 0;
        for (int v = 0; v < n; ++v) if (info_[v].in && info_[v].id == -1) {
            int id = static_cast<int>(cycles_.size());
            auto& cycle = cycles_.emplace_back();
            int u = v, count = 0;
            do {
                Vertex& a = info_[u];
                a.id = id;
                a.pos = static_cast<int>(cycle.size());
                a.head = v;
                count += a.subtree;
                cycle.push_back(u);
                u = p_[u];
            } while (u != v);
            counts_.push_back(count);
            for (auto it = cycle.rbegin(); it != cycle.rend(); ++it) {
                info_[*it].in = timer;
                order_[timer++] = *it;
            }
        }

        // Heavy-first DFS without recursion. The interval [in, in+subtree)
        // is contiguous for every non-cycle vertex.
        std::vector<int> pending;
        const int roots = timer;
        for (int i = 0; i < roots; ++i) {
            for (int u = child[order_[i]]; u != -1; u = sibling[u]) pending.push_back(u);
            while (!pending.empty()) {
                int head = pending.back();
                pending.pop_back();
                for (int v = head; v != -1; ) {
                    Vertex& a = info_[v];
                    const Vertex& parent = info_[p_[v]];
                    int heavy = a.head;
                    a.id = parent.id;
                    a.pos = parent.pos;
                    a.depth = parent.depth + 1;
                    a.head = head;
                    a.in = timer;
                    order_[timer++] = v;
                    for (int u = child[v]; u != -1; u = sibling[u])
                        if (u != heavy) pending.push_back(u);
                    v = heavy;
                }
            }
        }
    }
    int size() const { return static_cast<int>(p_.size()); }
    int next_vertex(int v) const { check(v); return p_[v]; }
    int cycle_id(int v) const { check(v); return info_[v].id; }
    int cycle_size(int v) const { return static_cast<int>(cycles_[cycle_id(v)].size()); }
    bool is_on_cycle(int v) const { return dist_to_cycle(v) == 0; }
    int cycle_entry(int v) const {
        check(v);
        return cycles_[info_[v].id][info_[v].pos];
    }
    int cycle_pos(int v) const { check(v); return info_[v].pos; }
    int dist_to_cycle(int v) const { check(v); return info_[v].depth; }
    const std::vector<int>& get_cycle(int id) const { return cycles_.at(id); }
    const std::vector<std::vector<int>>& get_cycles() const { return cycles_; }
    int component_id(int v) const { return cycle_id(v); }
    int component_size(int v) const { return counts_[cycle_id(v)]; }
    bool same_component(int u, int v) const { return cycle_id(u) == cycle_id(v); }
    int orbit_size(int v) const { return dist_to_cycle(v) + cycle_size(v); }
    int dist(int u, int v) const {
        if (!same_component(u, v)) return -1;
        const Vertex& a = info_[u];
        const Vertex& b = info_[v];
        if (!b.depth) {
            int delta = b.pos - a.pos;
            if (delta < 0) delta += static_cast<int>(cycles_[b.id].size());
            return a.depth + delta;
        }
        return b.in <= a.in && a.in < b.in + b.subtree ? a.depth - b.depth : -1;
    }
    bool reachable(int u, int v) const { return dist(u, v) != -1; }
    int jump(int v, K k) const {
        check(v);
        if (!k) return v;
        const Vertex& a = info_[v];
        K d = a.depth;
        if (k < d) return ancestor(v, static_cast<int>(k));
        const auto& c = cycles_[a.id];
        k -= d;
        if (k >= c.size()) k %= c.size();
        k += a.pos;
        if (k >= c.size()) k -= c.size();
        return c[k];
    }
    int to(int v, K k) const { return jump(v, k); }

    // Different depths can coincide only after both walkers enter the cycle.
    // Equal depths with the same entry meet at their first common ancestor.
    int first_meeting(int u, int v) const {
        if (!same_component(u, v)) return -1;
        if (u == v) return 0;
        if (info_[u].depth < info_[v].depth) std::swap(u, v);
        int d = info_[u].depth, delta = d - info_[v].depth;
        if (delta) {
            int c = static_cast<int>(cycles_[info_[u].id].size());
            int offset = info_[u].pos - info_[v].pos;
            if (offset < 0) offset += c;
            return delta % c == offset ? d : -1;
        }
        if (info_[u].pos != info_[v].pos) return -1;
        while (info_[u].head != info_[v].head) {
            int a = info_[u].head, b = info_[v].head;
            if (info_[a].depth > info_[b].depth) u = p_[a];
            else v = p_[b];
        }
        return d - std::min(info_[u].depth, info_[v].depth);
    }
    std::vector<int> get_orbit(int v) const {
        int n = orbit_size(v);
        std::vector<int> ans;
        ans.reserve(n);
        for (int i = 0; i < n; ++i) { ans.push_back(v); v = p_[v]; }
        return ans;
    }
};

#endif // FunctionalGraph_HPP
