#ifndef FunctionalGraphMonoid_HPP
#define FunctionalGraphMonoid_HPP

#include "FunctionalGraph.hpp"
#include <type_traits>

namespace functional_graph_detail {

// The group variant only needs the graph and prefix_. The monoid variant
// adds one aggregate per headward path and a range tree for partial paths.
template<class S, auto op, auto e, auto inv>
class Products {
    static constexpr bool group = !std::is_same_v<decltype(inv), std::nullptr_t>;
    FunctionalGraph graph_;
    std::vector<S> prefix_, top_, tree_;

    void build_ranges(const std::vector<S>& values) {
        const auto& info = graph_.info_;
        const auto& order = graph_.order_;
        std::size_t n = order.size();
        tree_.assign(2 * n, e());
        for (std::size_t i = 0; i < n; ++i) tree_[n + i] = values[order[i]];
        // In the 2n layout only complete, non-wrapping blocks can be queried.
        // Skip blocks spanning distinct paths, even during preprocessing.
        for (std::size_t l = n, r = 2 * n, width = 2; l + 1 < r; width *= 2) {
            l = (l + 1) / 2;
            r /= 2;
            for (std::size_t i = l; i < r; ++i) {
                std::size_t a = i * width - n, b = a + width - 1;
                if (info[order[a]].head == info[order[b]].head)
                    tree_[i] = op(tree_[2 * i + 1], tree_[2 * i]);
            }
        }
    }
    // order_ runs opposite to the direction of travel, also on each cycle.
    S range(int v, int len) const {
        std::size_t r = graph_.order_.size() + graph_.info_[v].in + 1;
        if (len == 1) return tree_[r - 1];
        S left = e(), right = e();
        for (std::size_t l = r - len; l < r; l /= 2, r /= 2) {
            if (l & 1) left = op(tree_[l++], left);
            if (r & 1) right = op(right, tree_[--r]);
        }
        return op(right, left);
    }
    std::pair<int, S> tree_jump(int v, int k) const {
        if constexpr (group) {
            int u = graph_.ancestor(v, k);
            return {u, op(prefix_[v], inv(prefix_[u]))};
        } else {
            S ans = e();
            while (k) {
                const auto& a = graph_.info_[v];
                int len = a.in - graph_.info_[a.head].in + 1;
                if (k < len) return {graph_.order_[a.in - k], op(ans, range(v, k))};
                ans = op(ans, top_[v]);
                v = graph_.p_[a.head];
                k -= len;
            }
            return {v, std::move(ans)};
        }
    }

public:
    using K = std::uint64_t;
    Products() = default;
    Products(const std::vector<int>& p, const std::vector<S>& values) { build(p, values); }
    void build(const std::vector<int>& p, const std::vector<S>& values) {
        doubling_detail::require(p.size() == values.size(), group ?
            "FunctionalGraphGroup: size mismatch" : "FunctionalGraphMonoid: size mismatch");
        // The input may be a cycle returned by graph().get_cycle(id).
        std::vector<S> base = values;
        graph_.build(p);
        prefix_ = std::move(base);
        if constexpr (!group) {
            top_ = prefix_;
            build_ranges(prefix_);
        }
        // On cycles prefix_[v] starts at position 0, top_[v] ends at c-1.
        for (const auto& c : graph_.cycles_) {
            for (std::size_t i = 1; i < c.size(); ++i)
                prefix_[c[i]] = op(prefix_[c[i - 1]], prefix_[c[i]]);
            if constexpr (!group) {
                for (std::size_t i = c.size() - 1; i > 0; --i)
                    top_[c[i - 1]] = op(top_[c[i - 1]], top_[c[i]]);
            }
        }
        // On trees prefix_[v] ends just before the entry and top_[v] at
        // the heavy-path head (inclusive). Parents precede children.
        for (int v : graph_.order_) {
            const auto& a = graph_.info_[v];
            if (a.depth <= 1) continue;
            prefix_[v] = op(prefix_[v], prefix_[graph_.p_[v]]);
            if constexpr (!group) {
                if (a.head != v) top_[v] = op(top_[v], top_[graph_.p_[v]]);
            }
        }
    }
    const FunctionalGraph& graph() const { return graph_; }
    int size() const { return graph_.size(); }
    int to(int v, K k) const { return graph_.jump(v, k); }
    std::pair<int, S> jump(int v, K k) const {
        K d = graph_.dist_to_cycle(v);
        if (!k) return {v, e()};
        if (k < d) return tree_jump(v, static_cast<int>(k));

        const auto& a = graph_.info_[v];
        const auto& c = graph_.cycles_[a.id];
        K pos = a.pos;
        S ans = d ? prefix_[v] : e();
        k -= d;
        if (!k) return {c[pos], std::move(ans)};

        // Consume the initial suffix, starting all complete turns at position
        // zero. Subtract before dividing so even UINT64_MAX cannot wrap.
        K suffix = c.size() - pos;
        if (k < suffix) {
            if (!pos) ans = op(ans, prefix_[c[k - 1]]);
            else if constexpr (group)
                ans = op(ans, op(inv(prefix_[c[pos - 1]]), prefix_[c[pos + k - 1]]));
            else ans = op(ans, range(c[pos], static_cast<int>(k)));
            return {c[pos + k], std::move(ans)};
        }
        if constexpr (group) {
            if (pos) ans = op(ans, op(inv(prefix_[c[pos - 1]]), prefix_[c.back()]));
            else ans = op(ans, prefix_[c.back()]);
        } else ans = op(ans, top_[c[pos]]);
        k -= suffix;
        if (k >= c.size()) {
            K count = k / c.size();
            k %= c.size();
            S power = prefix_[c.back()];
            while (true) {
                if (count & 1) ans = op(ans, power);
                count >>= 1;
                if (!count) break;
                power = op(power, power);
            }
        }
        if (k) ans = op(ans, prefix_[c[k - 1]]);
        return {c[k], std::move(ans)};
    }
    S prod(int v, K k) const { return jump(v, k).second; }
    S prod(int v, K l, K r) const {
        doubling_detail::require(l <= r, group ?
            "FunctionalGraphGroup: invalid interval" : "FunctionalGraphMonoid: invalid interval");
        return prod(to(v, l), r - l);
    }
};
} // namespace functional_graph_detail

template<class S, auto op, auto e>
class FunctionalGraphMonoid : public functional_graph_detail::Products<S, op, e, nullptr> {
public:
    using functional_graph_detail::Products<S, op, e, nullptr>::Products;
};

#endif // FunctionalGraphMonoid_HPP
