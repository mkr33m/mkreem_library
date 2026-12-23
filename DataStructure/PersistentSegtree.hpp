#ifndef PersistentSegtree_HPP
#define PersistentSegtree_HPP

#include <cassert>
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

// 完全永続セグメント木。初期版は 0、更新の戻り値は新しい版番号。
// 版を省略した操作は最新版が対象。節点 0 は全長にわたり単位元の部分木。
template <class S, auto op, auto e, class Index = int>
class PersistentSegtree {
    static_assert(std::is_integral_v<Index> && !std::is_same_v<Index, bool>);
    using Id = unsigned;
    struct Node {
        Id left, right;
        S value;
    };
    // 拡張時に全過去版をコピーしない。最初のページは小さく開始する。
    static constexpr Id page_size = 4096;
    std::vector<std::vector<Node>> pages_;
    Id used_ = 0;
    std::vector<Id> roots_;
    Index n_;

    const Node& node(Id p) const { return pages_[p / page_size][p % page_size]; }
    Id append(Node x) {
        if (used_ == std::numeric_limits<Id>::max())
            throw std::length_error("PersistentSegtree: too many nodes");
        if (used_ % page_size == 0) {
            pages_.emplace_back();
            if (used_) pages_.back().reserve(page_size);
        }
        pages_.back().push_back(std::move(x));
        return used_++;
    }
    Id join(Id a, Id b) {
        if (!a && !b) return 0;
        return append({a, b, op(node(a).value, node(b).value)});
    }
    Id top(int t) const {
        assert(0 <= t && t < version_count());
        return roots_[t];
    }
    int save(Id p) {
        if (version_count() == std::numeric_limits<int>::max())
            throw std::length_error("PersistentSegtree: too many versions");
        roots_.push_back(p);
        return version();
    }
    static Index checked_size(std::size_t n) {
        if (n > std::size_t(std::numeric_limits<Index>::max()))
            throw std::length_error("PersistentSegtree: invalid size");
        return static_cast<Index>(n);
    }
    Id build(Index l, Index r, const std::vector<S>& a) {
        if (r - l == 1) return append({0, 0, a[l]});
        const Index m = l + (r - l) / 2;
        const Id left = build(l, m, a);
        return join(left, build(m, r, a));
    }
    template <bool Add>
    Id update(Id p, Index l, Index r, Index i, S& x) {
        if (r - l == 1) {
            if constexpr (Add) return append({0, 0, op(node(p).value, std::move(x))});
            else return append({0, 0, std::move(x)});
        }
        // 先に番号を取り出す。再帰中にページの再確保が起こり得る。
        const Index m = l + (r - l) / 2;
        const Id a = node(p).left, b = node(p).right;
        if (i < m) return join(update<Add>(a, l, m, i, x), b);
        return join(a, update<Add>(b, m, r, i, x));
    }
    Id splice(Id to, Id from, Index l, Index r, Index a, Index b) {
        if (from == to || b <= l || r <= a) return to;
        if (a <= l && r <= b) return from;
        const Index m = l + (r - l) / 2;
        const Id u = splice(node(to).left, node(from).left, l, m, a, b);
        const Id v = splice(node(to).right, node(from).right, m, r, a, b);
        if (node(to).left == u && node(to).right == v) return to;
        if (node(from).left == u && node(from).right == v) return from;
        return join(u, v);
    }
    S fold(Id p, Index l, Index r, Index a, Index b) const {
        if (!p) return e();
        const Node& x = node(p);
        if (a <= l && r <= b) return x.value;
        const Index m = l + (r - l) / 2;
        if (b <= m) return fold(x.left, l, m, a, b);
        if (a >= m) return fold(x.right, m, r, a, b);
        return op(fold(x.left, l, m, a, b), fold(x.right, m, r, a, b));
    }
    template <bool Reverse, class F>
    bool search(Id p, Index l, Index r, Index& bound, F& f, S& acc) const {
        if (!p || (Reverse ? bound <= l : r <= bound)) return false;
        const Node& a = node(p);
        if (Reverse ? r <= bound : bound <= l) {
            S next = Reverse ? op(a.value, acc) : op(acc, a.value);
            if (f(next)) {
                acc = std::move(next);
                return false;
            }
            if (r - l == 1) {
                bound = Reverse ? r : l;
                return true;
            }
        }
        const Index m = l + (r - l) / 2;
        if constexpr (Reverse)
            return search<true>(a.right, m, r, bound, f, acc) ||
                   search<true>(a.left, l, m, bound, f, acc);
        else
            return search<false>(a.left, l, m, bound, f, acc) ||
                   search<false>(a.right, m, r, bound, f, acc);
    }

public:
    explicit PersistentSegtree(Index n = 0) : roots_(1, 0), n_(n) {
        if (n < 0) throw std::length_error("PersistentSegtree: negative size");
        append({0, 0, e()});
    }
    explicit PersistentSegtree(const std::vector<S>& a)
        : PersistentSegtree(checked_size(a.size())) {
        if (n_) roots_[0] = build(0, n_, a);
    }

    Index size() const { return n_; }
    bool empty() const { return n_ == 0; }
    int version_count() const { return static_cast<int>(roots_.size()); }
    int version() const { return version_count() - 1; }
    std::size_t node_count() const { return used_ - 1; }
    int fork(int t) { return save(top(t)); }
    int set(Index i, S x, int t) {
        assert(0 <= i && i < n_);
        return save(update<false>(top(t), 0, n_, i, x));
    }
    int set(Index i, S x) { return set(i, std::move(x), version()); }
    int add(Index i, S x, int t) {
        assert(0 <= i && i < n_);
        return save(update<true>(top(t), 0, n_, i, x));
    }
    int add(Index i, S x) { return add(i, std::move(x), version()); }
    // 版 t の [l,r) を版 from の同じ区間で置き換えた新しい版を作る。
    int copy_range(Index l, Index r, int from, int t) {
        assert(0 <= l && l <= r && r <= n_);
        const Id a = top(t), b = top(from);
        return save(l == r ? a : splice(a, b, 0, n_, l, r));
    }
    int copy_range(Index l, Index r, int from) { return copy_range(l, r, from, version()); }

    S get(Index i, int t) const {
        assert(0 <= i && i < n_);
        Id p = top(t);
        Index l = 0, r = n_;
        while (p && r - l > 1) {
            const Index m = l + (r - l) / 2;
            if (i < m) { p = node(p).left; r = m; }
            else { p = node(p).right; l = m; }
        }
        return node(p).value;
    }
    S get(Index i) const { return get(i, version()); }
    S prod(Index l, Index r, int t) const {
        assert(0 <= l && l <= r && r <= n_);
        const Id p = top(t);
        return l == r ? e() : fold(p, 0, n_, l, r);
    }
    S prod(Index l, Index r) const { return prod(l, r, version()); }
    S all_prod(int t) const { return node(top(t)).value; }
    S all_prod() const { return all_prod(version()); }
    template <class F>
    Index max_right(Index l, F f, int t) const {
        assert(0 <= l && l <= n_ && f(e()));
        S acc = e();
        return search<false>(top(t), 0, n_, l, f, acc) ? l : n_;
    }
    template <class F>
    Index max_right(Index l, F f) const { return max_right(l, f, version()); }
    template <auto f>
    Index max_right(Index l, int t) const { return max_right(l, f, t); }
    template <auto f>
    Index max_right(Index l) const { return max_right(l, f, version()); }
    template <class F>
    Index min_left(Index r, F f, int t) const {
        assert(0 <= r && r <= n_ && f(e()));
        S acc = e();
        return search<true>(top(t), 0, n_, r, f, acc) ? r : 0;
    }
    template <class F>
    Index min_left(Index r, F f) const { return min_left(r, f, version()); }
    template <auto f>
    Index min_left(Index r, int t) const { return min_left(r, f, t); }
    template <auto f>
    Index min_left(Index r) const { return min_left(r, f, version()); }

    // 個数の和専用。版 b − 版 a の各要素が非負のとき、0-indexed で k 番目の座標。
    Index kth(int a, int b, S k) const {
        Id p = top(a), q = top(b);
        assert(S(0) <= k && k < node(q).value - node(p).value);
        Index l = 0, r = n_;
        while (r - l > 1) {
            const Index m = l + (r - l) / 2;
            const Id u = node(p).left, v = node(q).left;
            const S cnt = node(v).value - node(u).value;
            if (k < cnt) {
                p = u; q = v; r = m;
            } else {
                k -= cnt; p = node(p).right; q = node(q).right; l = m;
            }
        }
        return l;
    }
};

#endif // PersistentSegtree_HPP
