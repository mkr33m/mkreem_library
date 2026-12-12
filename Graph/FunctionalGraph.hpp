#ifndef FunctionalGraph_HPP
#define FunctionalGraph_HPP

#include "../Algorithm/Doubling.hpp"
#include <cstdint>
#include <vector>

class FunctionalGraph {
    std::vector<int> p_, cid_, entry_, pos_, depth_, tin_, tout_, counts_;
    std::vector<std::vector<int>> cycles_;
    Doubling<> lift_;

    void check(int v) const {
        if (v < 0 || v >= size()) throw std::out_of_range("FunctionalGraph vertex");
    }

public:
    using K = std::uint64_t;
    FunctionalGraph() = default;
    explicit FunctionalGraph(const std::vector<int>& p) { build(p); }

    void build(const std::vector<int>& p) {
        doubling_detail::validate(p, false);
        p_ = p;
        int n = size();
        cid_.assign(n, -1);
        entry_.assign(n, -1);
        pos_.assign(n, -1);
        depth_.assign(n, 0);
        tin_.resize(n);
        tout_.resize(n);
        counts_.clear();
        cycles_.clear();
        std::vector<int> indeg(n, 0), removed;
        std::vector<std::vector<int>> rev(n);
        for (int v = 0; v < n; ++v) {
            ++indeg[p_[v]];
            rev[p_[v]].push_back(v);
        }
        for (int v = 0; v < n; ++v) if (!indeg[v]) removed.push_back(v);
        for (std::size_t i = 0; i < removed.size(); ++i) {
            int v = p_[removed[i]];
            if (--indeg[v] == 0) removed.push_back(v);
        }
        for (int v = 0; v < n; ++v) if (indeg[v] && cid_[v] == -1) {
            int id = static_cast<int>(cycles_.size());
            cycles_.emplace_back();
            int u = v;
            do {
                cid_[u] = id;
                entry_[u] = u;
                pos_[u] = static_cast<int>(cycles_.back().size());
                cycles_.back().push_back(u);
                u = p_[u];
            } while (u != v);
            counts_.push_back(static_cast<int>(cycles_.back().size()));
        }
        for (auto it = removed.rbegin(); it != removed.rend(); ++it) {
            int v = *it, u = p_[v];
            cid_[v] = cid_[u];
            entry_[v] = entry_[u];
            pos_[v] = pos_[u];
            depth_[v] = depth_[u] + 1;
            ++counts_[cid_[v]];
        }
        // Euler intervals in the incoming trees, ignoring cycle edges.
        int timer = 0;
        std::vector<int> stack;
        for (const auto& c : cycles_) for (int root : c) {
            stack.push_back(root);
            while (!stack.empty()) {
                int v = stack.back();
                stack.pop_back();
                if (v < 0) {
                    tout_[~v] = timer;
                } else {
                    tin_[v] = timer++;
                    stack.push_back(~v);
                    for (int u : rev[v]) if (depth_[u] != 0) stack.push_back(u);
                }
            }
        }
        // Only the acyclic part needs lifting, hence O(log N) levels.
        int max_depth = 0;
        for (int d : depth_) max_depth = std::max(max_depth, d);
        lift_.build(p_, static_cast<K>(max_depth));
    }
    int size() const { return static_cast<int>(p_.size()); }
    int next_vertex(int v) const { check(v); return p_[v]; }
    int cycle_id(int v) const { check(v); return cid_[v]; }
    int cycle_size(int v) const { return static_cast<int>(cycles_[cycle_id(v)].size()); }
    bool is_on_cycle(int v) const { return dist_to_cycle(v) == 0; }
    int cycle_entry(int v) const { check(v); return entry_[v]; }
    // The entry's position is returned also for vertices outside the cycle.
    int cycle_pos(int v) const { check(v); return pos_[v]; }
    int dist_to_cycle(int v) const { check(v); return depth_[v]; }
    const std::vector<int>& get_cycle(int id) const { return cycles_.at(id); }
    const std::vector<std::vector<int>>& get_cycles() const { return cycles_; }
    int component_id(int v) const { return cycle_id(v); }
    int component_size(int v) const { return counts_[cycle_id(v)]; }
    bool same_component(int u, int v) const { return cycle_id(u) == cycle_id(v); }
    int orbit_size(int v) const { return dist_to_cycle(v) + cycle_size(v); }
    int dist(int u, int v) const {
        if (!same_component(u, v)) return -1;
        if (depth_[v] == 0) {
            int c = cycle_size(v);
            int delta = pos_[v] - pos_[u];
            if (delta < 0) delta += c;
            return depth_[u] + delta;
        }
        if (tin_[v] <= tin_[u] && tin_[u] < tout_[v])
            return depth_[u] - depth_[v];
        return -1;
    }
    bool reachable(int u, int v) const { return dist(u, v) != -1; }
    int jump(int v, K k) const {
        check(v);
        K d = static_cast<K>(depth_[v]);
        if (k < d) return lift_.to(v, k);
        const auto& c = cycles_[cid_[v]];
        return c[(static_cast<K>(pos_[v]) + (k - d) % c.size()) % c.size()];
    }
    int to(int v, K k) const { return jump(v, k); }
    // Simultaneous movement, including t=0; -1 means never.
    int first_meeting(int u, int v) const {
        if (!same_component(u, v)) return -1;
        if (u == v) return 0;
        int d = std::max(depth_[u], depth_[v]);
        if (jump(u, d) != jump(v, d)) return -1;
        if (depth_[u] != depth_[v]) return d;
        int t = 0;
        for (int b = doubling_detail::bit_width(d) - 1; b >= 0; --b) {
            int len = static_cast<int>(K(1) << b);
            if (len > d - t) continue;
            int a = lift_.next[b][u], z = lift_.next[b][v];
            if (a != z) { t += len; u = a; v = z; }
        }
        return t + 1;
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
