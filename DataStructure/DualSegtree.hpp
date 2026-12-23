#ifndef DualSegtree_HPP
#define DualSegtree_HPP

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

#include "detail/SegtreeNodes.hpp"

// mapping(f,x) = f(x), composition(f,g) = f ∘ g。
// 各葉から根に向かって、古い作用から新しい作用の順に並ぶ。
template <class S, class F, auto mapping, auto composition, auto id, bool Commutative = false>
class DualSegtreeAction {
    using Index = unsigned;
    Index n_ = 0;
    std::vector<S> data_;
    std::vector<F> lazy_;
    std::vector<unsigned char> pending_;

    static Index checked_size(std::size_t n) {
        if (n > std::numeric_limits<int>::max())
            throw std::length_error("DualSegtree: invalid size");
        return static_cast<Index>(n);
    }

    void mark(Index p, const F& f) {
        if (p >= n_) {
            data_[p - n_] = mapping(f, data_[p - n_]);
            return;
        }
        if constexpr (!Commutative) pending_[p] = 1;
        lazy_[p] = composition(f, lazy_[p]);
    }

    void push(Index p) {
        if constexpr (!Commutative) {
            if (!pending_[p]) return;
            pending_[p] = 0;
        } else if constexpr (std::is_integral_v<F>) {
            if (lazy_[p] == id()) return;
        }
        mark(2 * p, lazy_[p]);
        mark(2 * p + 1, lazy_[p]);
        lazy_[p] = id();
    }

    void expose(Index p) {
        for (int h = segtree_nodes_detail::high_bit(p); h; --h) push(p >> h);
    }

    // 端点をまたぐ節点だけを根から降ろす。葉を [n,2n) に詰めているので
    // 左右の葉の深さが異なることがある。同じ深さなら共通部分は一度でよい。
    void expose(Index l, Index r) {
        const int a = segtree_nodes_detail::low_bit(l);
        const int b = segtree_nodes_detail::low_bit(r);
        const int h = segtree_nodes_detail::high_bit(l ^ (r - 1));
        int i = segtree_nodes_detail::high_bit(l), j = segtree_nodes_detail::high_bit(r - 1);
        if (i == j) {
            for (; i > h && i > std::min(a, b); --i) push(l >> i);
            j = i;
        }
        for (; i > a && j > b; --i, --j) {
            push(l >> i);
            push((r - 1) >> j);
        }
        for (; i > a; --i) push(l >> i);
        for (; j > b; --j) push((r - 1) >> j);
    }

    void collect(Index p, const F& newer, std::vector<S>& out) const {
        if (p >= n_) {
            out[p - n_] = mapping(newer, std::move(out[p - n_]));
            return;
        }
        if (!Commutative && !pending_[p]) {
            collect(2 * p, newer, out);
            collect(2 * p + 1, newer, out);
        } else {
            const F f = composition(newer, lazy_[p]);
            collect(2 * p, f, out);
            collect(2 * p + 1, f, out);
        }
    }

public:
    DualSegtreeAction() = default;
    explicit DualSegtreeAction(int n) : DualSegtreeAction(n, S{}) {}
    DualSegtreeAction(int n, const S& value)
        : n_(checked_size(n)), data_(n_, value), lazy_(n_, id()), pending_(Commutative ? 0 : n_) {}
    explicit DualSegtreeAction(std::vector<S> values)
        : n_(checked_size(values.size())), data_(std::move(values)),
          lazy_(n_, id()), pending_(Commutative ? 0 : n_) {}

    int size() const { return static_cast<int>(n_); }
    bool empty() const { return n_ == 0; }
    void clear() { clear(S{}); }
    void clear(const S& value) {
        std::fill(data_.begin(), data_.end(), value);
        std::fill(lazy_.begin(), lazy_.end(), id());
        std::fill(pending_.begin(), pending_.end(), 0);
    }

    void apply_all(const F& f) {
        if (n_) mark(1, f);
    }
    void apply(int i, const F& f) {
        assert(0 <= i && i < size());
        if constexpr (!Commutative) expose(n_ + i);
        data_[i] = mapping(f, data_[i]);
    }
    void apply(int l, int r, const F& f) {
        assert(0 <= l && l <= r && r <= size());
        if constexpr (!Commutative) {
            if (l == r) return;
            if (l == 0 && r == size()) return apply_all(f);
            if (r == l + 1) return apply(l, f);
            expose(n_ + l, n_ + r);
        }
        segtree_nodes_detail::for_nodes(n_, l, r, [&](Index p) { mark(p, f); });
    }

    S get(int i) const {
        assert(0 <= i && i < size());
        S x = data_[i];
        for (Index p = (n_ + i) >> 1; p; p >>= 1) {
            if (Commutative || pending_[p]) x = mapping(lazy_[p], std::move(x));
        }
        return x;
    }
    S operator[](int i) const { return get(i); }
    S operator()(int i) const { return get(i); }
    void set(int i, S x) {
        assert(0 <= i && i < size());
        expose(n_ + i);
        data_[i] = std::move(x);
    }

    // 全点を O(n) で取得。木を変更せず、戻り値以外は再帰スタックだけを使う。
    std::vector<S> materialize() const {
        std::vector<S> out = data_;
        if (!empty()) collect(1, id(), out);
        return out;
    }
};

namespace dual_segtree_detail {
template <class S, auto op>
S append(const S& newer, const S& older) { return op(older, newer); }
} // namespace dual_segtree_detail

// 同じ型の値を op(現在値, 追加値) で右に連結する場合。
template <class S, auto op, auto e, bool Commutative = false>
class DualSegtree : public DualSegtreeAction<S, S, dual_segtree_detail::append<S, op>,
                                             dual_segtree_detail::append<S, op>, e, Commutative> {
    using Base = DualSegtreeAction<S, S, dual_segtree_detail::append<S, op>,
                                   dual_segtree_detail::append<S, op>, e, Commutative>;
public:
    using Base::Base;
    using Base::clear;
    DualSegtree() = default;
    explicit DualSegtree(int n) : Base(n, e()) {}
    void clear() { Base::clear(e()); }
};

#endif // DualSegtree_HPP
