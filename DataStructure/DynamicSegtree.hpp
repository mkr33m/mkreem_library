#ifndef DynamicSegtree_HPP
#define DynamicSegtree_HPP

#include <cassert>
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

// 未登録の座標は単位元。分岐しない経路を省き、登録点 K 個につき最大 2K-1 節点。
template <class S, auto op, auto e, class Coord = long long>
class DynamicSegtree {
    static_assert(std::is_integral_v<Coord> && !std::is_same_v<Coord, bool>);
    using U = std::make_unsigned_t<Coord>;
    using Id = unsigned;
    struct Node {
        Coord lo, hi; // 実際に登録された最小・最大座標（両端を含む）
        Id child[2];
        S value;
        bool leaf() const { return lo == hi; }
        // 最高位の相違ビットが分岐位置。負数を含めても同じ側の端点との xor が小さい。
        bool side(Coord x) const { return U(x ^ lo) > U(x ^ hi); }
    };
    Coord left_, right_;
    Id root_ = 0, free_ = 0;
    std::size_t count_ = 0;
    std::vector<Node> pool_;

    static int width(U x) {
#if defined(__GNUC__) || defined(__clang__)
        if constexpr (sizeof(U) <= sizeof(unsigned long long))
            return x ? std::numeric_limits<unsigned long long>::digits - __builtin_clzll(x) : 0;
#endif
        int w = 0;
        for (; x; x >>= 1) ++w;
        return w;
    }

    Id allocate(Node node) {
        if (free_) {
            const Id p = free_;
            free_ = pool_[p - 1].child[0];
            pool_[p - 1] = std::move(node);
            return p;
        }
        if (pool_.size() == std::numeric_limits<Id>::max())
            throw std::length_error("DynamicSegtree: too many nodes");
        pool_.push_back(std::move(node));
        return static_cast<Id>(pool_.size());
    }
    void release(Id p) {
        pool_[p - 1].child[0] = free_;
        free_ = p;
    }
    void pull(Node& a) {
        const Node& b = pool_[a.child[0] - 1];
        const Node& c = pool_[a.child[1] - 1];
        a.lo = b.lo;
        a.hi = c.hi;
        a.value = op(b.value, c.value);
    }
    template <bool Add>
    Id update(Id p, Coord x, S& v) {
        Node& a = pool_[p - 1];
        if (a.leaf() && x == a.lo) {
            if constexpr (Add) a.value = op(a.value, std::move(v));
            else a.value = std::move(v);
            return p;
        }
        // 共通接頭辞の外側なら、この部分木の上に新しい分岐を置く。
        if ((x < a.lo || a.hi < x) && width(U(x ^ a.lo)) > width(U(a.lo ^ a.hi))) {
            const bool before = x < a.lo;
            const Id q = allocate({x, x, {0, 0}, std::move(v)});
            // allocate が再確保する場合があるため、以降は番号で引き直す。
            const Id l = before ? q : p, r = before ? p : q;
            const Node& b = pool_[l - 1];
            const Node& c = pool_[r - 1];
            ++count_;
            return allocate({b.lo, c.hi, {l, r}, op(b.value, c.value)});
        }
        const bool d = a.side(x);
        const Id next = update<Add>(a.child[d], x, v);
        pool_[p - 1].child[d] = next;
        pull(pool_[p - 1]);
        return p;
    }
    template <bool Add>
    void write(Coord x, S& v) {
        assert(left_ <= x && x < right_);
        if (!root_) {
            root_ = allocate({x, x, {0, 0}, std::move(v)});
            count_ = 1;
        } else root_ = update<Add>(root_, x, v);
    }
    bool erase_at(Id& p, Coord x) {
        Node& a = pool_[p - 1];
        if (x < a.lo || a.hi < x) return false;
        if (a.leaf()) {
            release(p);
            p = 0;
            --count_;
            return true;
        }
        const bool d = a.side(x);
        if (!erase_at(a.child[d], x)) return false;
        if (a.child[d]) pull(a);
        else {
            const Id other = a.child[!d];
            release(p);
            p = other;
        }
        return true;
    }
    void fold(Id p, Coord l, Coord r, S& acc) const {
        const Node& a = pool_[p - 1];
        if (a.hi < l || r <= a.lo) return;
        if (l <= a.lo && a.hi < r) {
            acc = op(std::move(acc), a.value);
            return;
        }
        fold(a.child[0], l, r, acc);
        fold(a.child[1], l, r, acc);
    }

    // 偽になった最初の葉の位置を返す。未登録部分を丸ごと飛ばしてよい。
    template <bool Reverse, class F>
    bool search(Id p, Coord& bound, F& f, S& acc) const {
        const Node& a = pool_[p - 1];
        if (Reverse ? bound <= a.lo : a.hi < bound) return false;
        if (Reverse ? a.hi < bound : bound <= a.lo) {
            S next = Reverse ? op(a.value, acc) : op(acc, a.value);
            if (f(next)) {
                acc = std::move(next);
                return false;
            }
            if (a.leaf()) {
                bound = Reverse ? Coord(a.lo + 1) : a.lo;
                return true;
            }
        }
        return search<Reverse>(a.child[Reverse], bound, f, acc) ||
               search<Reverse>(a.child[!Reverse], bound, f, acc);
    }

public:
    explicit DynamicSegtree(Coord n) : DynamicSegtree(0, n) {}
    DynamicSegtree(Coord l, Coord r) : left_(l), right_(r) { assert(l <= r); }

    std::size_t size() const { return count_; }
    bool empty() const { return !root_; }
    void reserve(std::size_t points) {
        if (points > std::numeric_limits<Id>::max() / 2u + 1u)
            throw std::length_error("DynamicSegtree: too many points");
        if (points) pool_.reserve(points + (points - 1));
    }
    void clear() {
        pool_.clear();
        root_ = free_ = 0;
        count_ = 0;
    }
    void set(Coord i, S x) { write<false>(i, x); }
    void add(Coord i, S x) { write<true>(i, x); }
    bool erase(Coord i) {
        assert(left_ <= i && i < right_);
        return root_ && erase_at(root_, i);
    }
    S get(Coord i) const {
        assert(left_ <= i && i < right_);
        Id p = root_;
        while (p) {
            const Node& a = pool_[p - 1];
            if (i < a.lo || a.hi < i) break;
            if (a.leaf()) return a.value;
            p = a.child[a.side(i)];
        }
        return e();
    }
    S prod(Coord l, Coord r) const {
        assert(left_ <= l && l <= r && r <= right_);
        S acc = e();
        if (root_ && l != r) fold(root_, l, r, acc);
        return acc;
    }
    S all_prod() const { return root_ ? pool_[root_ - 1].value : e(); }

    template <class F>
    Coord max_right(Coord l, F f) const {
        assert(left_ <= l && l <= right_ && f(e()));
        S acc = e();
        return root_ && search<false>(root_, l, f, acc) ? l : right_;
    }
    template <auto f>
    Coord max_right(Coord l) const { return max_right(l, f); }
    template <class F>
    Coord min_left(Coord r, F f) const {
        assert(left_ <= r && r <= right_ && f(e()));
        S acc = e();
        return root_ && search<true>(root_, r, f, acc) ? r : left_;
    }
    template <auto f>
    Coord min_left(Coord r) const { return min_left(r, f); }
};

#endif // DynamicSegtree_HPP
