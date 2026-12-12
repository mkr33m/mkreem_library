#ifndef FunctionalGraphGroup_HPP
#define FunctionalGraphGroup_HPP

#include "FunctionalGraph.hpp"

// inv(a) returns the two-sided inverse; the group need not be commutative.
template<class S, auto op, auto e, auto inv>
class FunctionalGraphGroup {
    FunctionalGraph graph_;
    std::vector<S> tail_;
    std::vector<std::vector<S>> pref_;

    static S power(S a, std::uint64_t k) {
        S ans = e();
        while (k) {
            if (k & 1) ans = op(ans, a);
            k >>= 1;
            if (k) a = op(a, a);
        }
        return ans;
    }
    S cycle_part(int v, std::uint64_t length) const {
        const auto& p = pref_[graph_.cycle_id(v)];
        std::uint64_t c = p.size() - 1, pos = graph_.cycle_pos(v);
        S ans = e();
        if (length >= c) {
            S turn = op(op(inv(p[pos]), p.back()), p[pos]);
            ans = power(turn, length / c);
        }
        std::uint64_t r = length % c;
        if (r <= c - pos) return op(ans, op(inv(p[pos]), p[pos + r]));
        return op(ans, op(op(inv(p[pos]), p.back()), p[r - (c - pos)]));
    }

public:
    using K = std::uint64_t;
    FunctionalGraphGroup() = default;
    FunctionalGraphGroup(const std::vector<int>& p, const std::vector<S>& values) {
        build(p, values);
    }
    void build(const std::vector<int>& p, const std::vector<S>& values) {
        doubling_detail::require(p.size() == values.size(), "FunctionalGraphGroup: size mismatch");
        graph_.build(p);
        int n = graph_.size();
        tail_.assign(n, e());
        pref_.clear();
        std::vector<std::vector<int>> rev(n);
        for (int v = 0; v < n; ++v) rev[p[v]].push_back(v);
        std::vector<int> queue;
        for (const auto& c : graph_.get_cycles()) {
            std::vector<S> row;
            row.reserve(c.size() + 1);
            row.push_back(e());
            for (int v : c) {
                row.push_back(op(row.back(), values[v]));
                queue.push_back(v);
            }
            pref_.push_back(std::move(row));
        }
        for (std::size_t i = 0; i < queue.size(); ++i) {
            int v = queue[i];
            for (int u : rev[v]) if (!graph_.is_on_cycle(u)) {
                tail_[u] = op(values[u], tail_[v]);
                queue.push_back(u);
            }
        }
    }
    const FunctionalGraph& graph() const { return graph_; }
    int size() const { return graph_.size(); }
    int to(int v, K k) const { return graph_.jump(v, k); }
    S prod(int v, K k) const {
        K d = graph_.dist_to_cycle(v);
        if (k <= d) return op(tail_[v], inv(tail_[to(v, k)]));
        return op(tail_[v], cycle_part(graph_.cycle_entry(v), k - d));
    }
    S prod(int v, K l, K r) const {
        doubling_detail::require(l <= r, "FunctionalGraphGroup: invalid interval");
        return prod(to(v, l), r - l);
    }
    std::pair<int, S> jump(int v, K k) const { return {to(v, k), prod(v, k)}; }
};

#endif // FunctionalGraphGroup_HPP
