#ifndef BidirectionalDoubling_HPP
#define BidirectionalDoubling_HPP

#include "Doubling.hpp"
#include <type_traits>

// A permutation, with independent optional source values for each direction.
template<class S = void, auto op = nullptr, auto e = nullptr>
class BidirectionalDoubling {
    using Value = std::conditional_t<std::is_void_v<S>, int, S>;
    Doubling<S, op, e> forward_, backward_;

    static std::vector<int> inverse(const std::vector<int>& p) {
        doubling_detail::validate(p, false);
        std::vector<int> q(p.size(), -1);
        for (int i = 0; i < static_cast<int>(p.size()); ++i) {
            doubling_detail::require(q[p[i]] == -1, "BidirectionalDoubling: not a permutation");
            q[p[i]] = i;
        }
        return q;
    }
    static std::uint64_t magnitude(std::int64_t k) {
        // Also valid for INT64_MIN (no signed negation).
        return k < 0 ? std::uint64_t(0) - static_cast<std::uint64_t>(k) : static_cast<std::uint64_t>(k);
    }

public:
    using K = std::uint64_t;
    explicit BidirectionalDoubling(const std::vector<int>& p, K k = doubling_detail::legacy_max)
        : forward_(p, k), backward_(inverse(p), k) {}
    BidirectionalDoubling(const std::vector<int>& p, const std::vector<Value>& a,
                          K k = doubling_detail::legacy_max)
        : BidirectionalDoubling(p, a, a, k) {}
    BidirectionalDoubling(const std::vector<int>& p, const std::vector<Value>& a,
                          const std::vector<Value>& b, K k = doubling_detail::legacy_max)
        : forward_(p, a, k), backward_(inverse(p), b, k) {}
    int size() const { return forward_.size(); }
    K max_k() const { return forward_.max_k(); }
    void reserve(K k) { forward_.reserve(k); backward_.reserve(k); }
    int next_vertex(int v) const { return forward_.next_vertex(v); }
    int prev_vertex(int v) const { return backward_.next_vertex(v); }
    int to_forward(int v, K k) const { return forward_.to(v, k); }
    int to_backward(int v, K k) const { return backward_.to(v, k); }
    auto jump_forward(int v, K k) const { return forward_.jump(v, k); }
    auto jump_backward(int v, K k) const { return backward_.jump(v, k); }
    Value prod_forward(int v, K k) const { return forward_.prod(v, k); }
    Value prod_backward(int v, K k) const { return backward_.prod(v, k); }
    Value prod_forward(int v, K l, K r) const { return forward_.prod(v, l, r); }
    Value prod_backward(int v, K l, K r) const { return backward_.prod(v, l, r); }
    int to(int v, std::int64_t k) const {
        return k < 0 ? to_backward(v, magnitude(k)) : to_forward(v, magnitude(k));
    }
    auto jump(int v, std::int64_t k) const {
        return k < 0 ? jump_backward(v, magnitude(k)) : jump_forward(v, magnitude(k));
    }
    Value prod(int v, std::int64_t k) const { return jump(v, k).second; }
};

#endif // BidirectionalDoubling_HPP
