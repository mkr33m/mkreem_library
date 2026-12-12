#ifndef DynamicRollingHash_HPP
#define DynamicRollingHash_HPP

#include "detail/rolling_hash_core.hpp"

// 各葉に絶対位置の重みを掛ける。区間長を各節点に持たず、加算だけで集約できる。
template<class T = char, int K = 1>
class BasicDynamicRollingHash
    : public rolling_hash_detail::RangeQueries<BasicDynamicRollingHash<T, K>, T, K> {
    using A = rolling_hash_detail::Arithmetic<K>;
    using H = typename A::H;
    using Ctx = RollingHashContext<K>;
    struct Node {
        H forward{}, backward{};
        void add(const Node& b) {
            forward = A::add(forward, b.forward);
            backward = A::add(backward, b.backward);
        }
    };
    Ctx ctx_;
    std::vector<T> symbols_;
    std::vector<Node> tree_;

    Node leaf(int i, T x) const {
        const H h = A::template encode<T>(x, ctx_.base());
        const auto& p = ctx_.powers();
        return {A::mul(h, p[size() - 1 - i]), A::mul(h, p[i])};
    }
    Node query(int l, int r) const {
        rolling_hash_detail::check_range(l, r, size());
        Node result;
        for (std::size_t a = symbols_.size() + l, b = symbols_.size() + r; a < b; a /= 2, b /= 2) {
            if (a & 1) result.add(tree_[a++]);
            if (b & 1) result.add(tree_[--b]);
        }
        return result;
    }

public:
    explicit BasicDynamicRollingHash(rolling_hash_detail::Input<T> s, Ctx ctx = {})
        : ctx_(std::move(ctx)) {
        const int n = rolling_hash_detail::length(s.size());
        ctx_.prepare(n);
        symbols_.assign(s.begin(), s.end());
        tree_.resize(2 * s.size());
        for (int i = 0; i < n; ++i) tree_[s.size() + i] = leaf(i, s[i]);
        for (std::size_t i = tree_.size(); i > 2; --i) tree_[(i - 1) / 2].add(tree_[i - 1]);
    }
    const Ctx& context() const { return ctx_; }
    int size() const { return static_cast<int>(symbols_.size()); }
    T at(int i) const {
        assert(0 <= i && i < size());
        return symbols_[i];
    }
    void set(int i, T x) {
        assert(0 <= i && i < size());
        if (symbols_[i] == x) return;
        symbols_[i] = x;
        const std::size_t pos = symbols_.size() + i;
        const Node next = leaf(i, x);
        const Node delta{A::sub(next.forward, tree_[pos].forward),
                         A::sub(next.backward, tree_[pos].backward)};
        for (std::size_t j = pos; j; j /= 2) tree_[j].add(delta);
    }
    H all_hash() const { return this->empty() ? H{} : tree_[1].forward; }
    H get(int l, int r) const {
        const Node x = query(l, r);
        return A::mul(x.forward, ctx_.inverse_powers()[size() - r]);
    }
    H get_reversed(int l, int r) const {
        const Node x = query(l, r);
        return A::mul(x.backward, ctx_.inverse_powers()[l]);
    }
    bool is_palindrome(int l, int r) const {
        const Node x = query(l, r);
        const auto& inv = ctx_.inverse_powers();
        return A::mul(x.forward, inv[size() - r]) == A::mul(x.backward, inv[l]);
    }
};

using DynamicRollingHash = BasicDynamicRollingHash<>;
using DoubleDynamicRollingHash = BasicDynamicRollingHash<char, 2>;

#endif // DynamicRollingHash_HPP
