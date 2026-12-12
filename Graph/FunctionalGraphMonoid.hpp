#ifndef FunctionalGraphMonoid_HPP
#define FunctionalGraphMonoid_HPP

#include "FunctionalGraph.hpp"

template<class S, auto op, auto e>
class FunctionalGraphMonoid {
    FunctionalGraph graph_;
    Doubling<S, op, e> db_;

    static S power(S a, std::uint64_t k) {
        S ans = e();
        while (k) {
            if (k & 1) ans = op(ans, a);
            k >>= 1;
            if (k) a = op(a, a);
        }
        return ans;
    }

public:
    using K = std::uint64_t;
    FunctionalGraphMonoid() = default;
    FunctionalGraphMonoid(const std::vector<int>& p, const std::vector<S>& values) {
        build(p, values);
    }
    void build(const std::vector<int>& p, const std::vector<S>& values) {
        doubling_detail::require(p.size() == values.size(), "FunctionalGraphMonoid: size mismatch");
        graph_.build(p);
        db_.build(p, values, static_cast<K>(p.size()));
    }
    const FunctionalGraph& graph() const { return graph_; }
    int size() const { return graph_.size(); }
    int to(int v, K k) const { return graph_.jump(v, k); }
    S prod(int v, K k) const {
        K d = graph_.dist_to_cycle(v);
        if (k <= d) return db_.prod(v, k);
        auto [entry, ans] = db_.jump(v, d);
        k -= d;
        K c = graph_.cycle_size(entry);
        if (k >= c) ans = op(ans, power(db_.prod(entry, c), k / c));
        return op(ans, db_.prod(entry, k % c));
    }
    S prod(int v, K l, K r) const {
        doubling_detail::require(l <= r, "FunctionalGraphMonoid: invalid interval");
        return prod(to(v, l), r - l);
    }
    std::pair<int, S> jump(int v, K k) const { return {to(v, k), prod(v, k)}; }
};

#endif // FunctionalGraphMonoid_HPP
