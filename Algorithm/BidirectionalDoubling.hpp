#ifndef BidirectionalDoubling_HPP
#define BidirectionalDoubling_HPP

#include "Doubling.hpp"
#include <type_traits>

// A permutation, with independent optional source values for each direction.
template<class S = void, auto op = nullptr, auto e = nullptr>
class BidirectionalDoubling {
    using Value = std::conditional_t<std::is_void_v<S>, int, S>;
    using Count = std::uint64_t;
    using Rows = std::vector<std::vector<Value>>;
    struct Location {
        int first, length, pos;
    };
    std::vector<Location> location_;
    std::vector<int> order_;
    Rows forward_, backward_;
    Count max_k_ = 0;

    void decompose(const std::vector<int>& p) {
        doubling_detail::validate(p, false);
        location_.assign(p.size(), {0, 0, -1});
        order_.reserve(p.size());
        for (int v = 0; v < size(); ++v) if (location_[v].pos == -1) {
            int first = static_cast<int>(order_.size()), u = v;
            do {
                doubling_detail::require(location_[u].pos == -1,
                                         "BidirectionalDoubling: not a permutation");
                location_[u].pos = static_cast<int>(order_.size()) - first;
                order_.push_back(u);
                u = p[u];
            } while (u != v);
            int last = static_cast<int>(order_.size());
            for (int i = first; i < last; ++i) {
                location_[order_[i]].first = first;
                location_[order_[i]].length = last - first;
            }
        }
    }
    void check(int v, Count k) const {
        if (v < -1 || v >= size() || k > max_k_)
            throw std::out_of_range("BidirectionalDoubling: vertex or step count");
    }
    // The reduced displacement fits int; avoid adding two large signed indices.
    template<bool Back>
    static int offset(const Location& loc, Count k) {
        int delta = static_cast<int>(k % loc.length);
        if constexpr (Back) {
            if (delta > loc.pos) return loc.length - (delta - loc.pos);
            return loc.pos - delta;
        } else {
            if (delta >= loc.length - loc.pos) return delta - (loc.length - loc.pos);
            return loc.pos + delta;
        }
    }
    template<bool Back>
    int move(int v, Count k) const {
        if (v == -1) return -1;
        const auto& loc = location_[v];
        return order_[loc.first + offset<Back>(loc, k)];
    }
    template<bool Back>
    auto walk(int v, Count k) const {
        check(v, k);
        if constexpr (std::is_void_v<S>) {
            return move<Back>(v, k);
        } else {
            if (v == -1 || !k) return std::pair<int, S>{v, e()};
            const auto& loc = location_[v];
            const auto& rows = Back ? backward_ : forward_;
            S acc = e();
            for (Count rem = k; rem; rem &= rem - 1) {
                int b = doubling_detail::low_bit(rem);
                int i = loc.first + offset<Back>(loc, k - rem);
                acc = op(acc, rows[b][i]);
            }
            return std::pair<int, S>{move<Back>(v, k), std::move(acc)};
        }
    }
    // Each cycle occupies one consecutive interval. Swapping the order of
    // the halves is not allowed: both rows are products in traversal order.
    void extend() {
        const auto& f = forward_.back();
        const auto& g = backward_.back();
        std::vector<Value> a, b;
        a.reserve(size());
        b.reserve(size());
        Count half = Count(1) << (forward_.size() - 1);
        for (int first = 0; first < size();) {
            int len = location_[order_[first]].length;
            int shift = static_cast<int>(half % len);
            int right = shift, left = shift == 0 ? 0 : len - shift;
            for (int i = 0; i < len; ++i) {
                a.push_back(op(f[first + i], f[first + right]));
                b.push_back(op(g[first + i], g[first + left]));
                if (++right == len) right = 0;
                if (++left == len) left = 0;
            }
            first += len;
        }
        forward_.push_back(std::move(a));
        backward_.push_back(std::move(b));
    }
    static std::uint64_t magnitude(std::int64_t k) {
        // Also valid for INT64_MIN (no signed negation).
        return k < 0 ? std::uint64_t(0) - static_cast<std::uint64_t>(k) : static_cast<std::uint64_t>(k);
    }

public:
    using K = std::uint64_t;
    explicit BidirectionalDoubling(const std::vector<int>& p, K k = doubling_detail::legacy_max) {
        static_assert(std::is_void_v<S>, "a value array is required");
        decompose(p);
        reserve(k);
    }
    BidirectionalDoubling(const std::vector<int>& p, const std::vector<Value>& a,
                          K k = doubling_detail::legacy_max)
        : BidirectionalDoubling(p, a, a, k) {}
    BidirectionalDoubling(const std::vector<int>& p, const std::vector<Value>& a,
                          const std::vector<Value>& b, K k = doubling_detail::legacy_max) {
        static_assert(!std::is_void_v<S>, "value arrays only for monoid version");
        doubling_detail::require(p.size() == a.size() && p.size() == b.size(),
                                 "BidirectionalDoubling: size mismatch");
        decompose(p);
        forward_.emplace_back();
        backward_.emplace_back();
        forward_[0].reserve(size());
        backward_[0].reserve(size());
        for (int v : order_) {
            forward_[0].push_back(a[v]);
            backward_[0].push_back(b[v]);
        }
        reserve(k);
    }
    int size() const { return static_cast<int>(location_.size()); }
    K max_k() const { return max_k_; }
    void reserve(K k) {
        if constexpr (!std::is_void_v<S>) {
            auto want = static_cast<std::size_t>(doubling_detail::bit_width(k));
            forward_.reserve(want);
            backward_.reserve(want);
            while (forward_.size() < want) extend();
        }
        max_k_ = std::max(max_k_, k);
    }
    int next_vertex(int v) const { check(v, 0); return move<false>(v, 1); }
    int prev_vertex(int v) const { check(v, 0); return move<true>(v, 1); }
    int to_forward(int v, K k) const { check(v, k); return move<false>(v, k); }
    int to_backward(int v, K k) const { check(v, k); return move<true>(v, k); }
    auto jump_forward(int v, K k) const { return walk<false>(v, k); }
    auto jump_backward(int v, K k) const { return walk<true>(v, k); }
    Value prod_forward(int v, K k) const { return jump_forward(v, k).second; }
    Value prod_backward(int v, K k) const { return jump_backward(v, k).second; }
    Value prod_forward(int v, K l, K r) const {
        doubling_detail::require(l <= r, "BidirectionalDoubling: invalid interval");
        check(v, r);
        return prod_forward(move<false>(v, l), r - l);
    }
    Value prod_backward(int v, K l, K r) const {
        doubling_detail::require(l <= r, "BidirectionalDoubling: invalid interval");
        check(v, r);
        return prod_backward(move<true>(v, l), r - l);
    }
    int to(int v, std::int64_t k) const {
        return k < 0 ? to_backward(v, magnitude(k)) : to_forward(v, magnitude(k));
    }
    auto jump(int v, std::int64_t k) const {
        return k < 0 ? jump_backward(v, magnitude(k)) : jump_forward(v, magnitude(k));
    }
    Value prod(int v, std::int64_t k) const { return jump(v, k).second; }
};

#endif // BidirectionalDoubling_HPP
