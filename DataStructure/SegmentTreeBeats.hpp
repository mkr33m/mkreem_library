#ifndef SegmentTreeBeats_HPP
#define SegmentTreeBeats_HPP

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <type_traits>
#include <vector>

// 整数列の区間 chmin / chmax / 加算 / 代入。全値は T、各区間和は Sum に収める。
// 極値に番兵を使わず、T の最小値・最大値も通常の値として扱う。
template <class T = long long, class Sum = std::conditional_t<(sizeof(T) <= 4), long long, T>>
class SegmentTreeBeats {
    static_assert(std::is_integral_v<T> && std::is_signed_v<T> && sizeof(T) <= 8);
public:
    struct Node {
        Sum sum{};
        T min = std::numeric_limits<T>::max(), max = std::numeric_limits<T>::lowest();
        int len = 0;
    };
private:
    using Id = std::size_t;
    using Delta = std::conditional_t<(sizeof(T) <= 4), long long, __int128>;
    enum class Op { Add, Assign, Chmin, Chmax };
    struct Block {
        T lo, hi, lo2, hi2;
        int nlo, nhi;
        Sum sum;
        Delta bias;
    };
    // 左右の子は p+1, p+2*(m-l)。葉数 n に対して 2n-1 節点だけ確保。
    int n_;
    std::vector<Block> tree_;

    static int checked(std::size_t n) {
        if (n > std::size_t(std::numeric_limits<int>::max()))
            throw std::length_error("SegmentTreeBeats: invalid size");
        return static_cast<int>(n);
    }
    static Node join(const Node& a, const Node& b) {
        return {Sum(a.sum + b.sum), std::min(a.min, b.min), std::max(a.max, b.max), a.len + b.len};
    }
    static Node read(const Block& x, int n) { return {x.sum, x.lo, x.hi, n}; }
    static void fill(Block& x, int n, T v) {
        x.lo = x.hi = x.lo2 = x.hi2 = v;
        x.nlo = x.nhi = n;
        x.sum = Sum(Delta(v) * n);
        x.bias = 0;
    }
    static void pull(Block& a, const Block& b, const Block& c) {
        a.sum = b.sum + c.sum;
        a.bias = 0;
        if (b.lo == c.lo) {
            a.lo = b.lo;
            a.nlo = b.nlo + c.nlo;
            a.lo2 = b.lo == b.hi ? c.lo2 : c.lo == c.hi ? b.lo2 : std::min(b.lo2, c.lo2);
        } else {
            const Block& x = b.lo < c.lo ? b : c;
            const Block& y = b.lo < c.lo ? c : b;
            a.lo = x.lo;
            a.nlo = x.nlo;
            a.lo2 = x.lo == x.hi ? y.lo : std::min(x.lo2, y.lo);
        }
        if (b.hi == c.hi) {
            a.hi = b.hi;
            a.nhi = b.nhi + c.nhi;
            a.hi2 = b.lo == b.hi ? c.hi2 : c.lo == c.hi ? b.hi2 : std::max(b.hi2, c.hi2);
        } else {
            const Block& x = b.hi > c.hi ? b : c;
            const Block& y = b.hi > c.hi ? c : b;
            a.hi = x.hi;
            a.nhi = x.nhi;
            a.hi2 = x.lo == x.hi ? y.hi : std::max(x.hi2, y.hi);
        }
    }
    static void shift(Block& a, int n, Delta v) {
        a.sum = Sum(a.sum + v * n);
        a.lo = T(a.lo + v);
        a.hi = T(a.hi + v);
        a.lo2 = T(a.lo2 + v);
        a.hi2 = T(a.hi2 + v);
        a.bias += v;
    }
    // 第 2 最大値より大きい上限（第 2 最小値より小さい下限）だけを遅延。
    static void cap(Block& a, T v) {
        a.sum = Sum(a.sum + (Delta(v) - a.hi) * a.nhi);
        if (a.lo2 == a.hi) a.lo2 = v;
        a.hi = v;
    }
    static void floor_at(Block& a, T v) {
        a.sum = Sum(a.sum + (Delta(v) - a.lo) * a.nlo);
        if (a.hi2 == a.lo) a.hi2 = v;
        a.lo = v;
    }

    static void propagate(Block& a, int n, const Block& parent) {
        const Delta d = parent.bias;
        if (!d) {
            if (a.hi <= parent.hi && parent.lo <= a.lo) return;
            if (a.lo == a.hi) {
                fill(a, n, std::clamp(a.lo, parent.lo, parent.hi));
                return;
            }
            if (a.hi > parent.hi) cap(a, parent.hi);
            if (a.lo < parent.lo) floor_at(a, parent.lo);
            return;
        }
        const Delta l = a.lo + d, h = a.hi + d;
        if (parent.lo <= l && h <= parent.hi) { shift(a, n, d); return; }
        if (h <= parent.lo) { fill(a, n, parent.lo); return; }
        if (l >= parent.hi) { fill(a, n, parent.hi); return; }
        // 加算を先に T に落とすと、上限・下限を適用する直前だけ桁あふれし得る。
        // 極値以外は加算のみ。異なる値が 2 個のときは第 2 極値も補正する。
        const T lo = T(std::max<Delta>(l, parent.lo)), hi = T(std::min<Delta>(h, parent.hi));
        a.sum = Sum(__int128(a.sum) + __int128(d) * n +
                    __int128(lo - l) * a.nlo + __int128(hi - h) * a.nhi);
        a.lo2 = a.lo2 == a.hi ? hi : T(a.lo2 + d);
        a.hi2 = a.hi2 == a.lo ? lo : T(a.hi2 + d);
        a.lo = lo;
        a.hi = hi;
        a.bias += d;
    }
    void push(Id p, Id q, int left, int right) {
        Block& a = tree_[p];
        if (a.lo == a.hi) {
            fill(tree_[p + 1], left, a.lo);
            fill(tree_[q], right, a.lo);
        } else {
            propagate(tree_[p + 1], left, a);
            propagate(tree_[q], right, a);
        }
        a.bias = 0;
    }
    void build(Id p, int l, int r, const std::vector<T>& a) {
        if (r - l == 1) { fill(tree_[p], 1, a[l]); return; }
        const int m = l + (r - l) / 2;
        const Id q = p + 2 * Id(m - l);
        build(p + 1, l, m, a);
        build(q, m, r, a);
        pull(tree_[p], tree_[p + 1], tree_[q]);
    }

    template <Op kind>
    void change(Id p, int l, int r, int start, int end, T v) {
        Block& a = tree_[p];
        if constexpr (kind == Op::Chmin) { if (a.hi <= v) return; }
        if constexpr (kind == Op::Chmax) { if (a.lo >= v) return; }
        if (start <= l && r <= end) {
            if constexpr (kind == Op::Add) { shift(a, r - l, v); return; }
            if constexpr (kind == Op::Assign) { fill(a, r - l, v); return; }
            if constexpr (kind == Op::Chmin) {
                if (v <= a.lo) { fill(a, r - l, v); return; }
                if (v > a.hi2) { cap(a, v); return; }
            }
            if constexpr (kind == Op::Chmax) {
                if (v >= a.hi) { fill(a, r - l, v); return; }
                if (v < a.lo2) { floor_at(a, v); return; }
            }
        }
        const int m = l + (r - l) / 2;
        const Id q = p + 2 * Id(m - l);
        push(p, q, m - l, r - m);
        if (start < m) change<kind>(p + 1, l, m, start, end, v);
        if (m < end) change<kind>(q, m, r, start, end, v);
        pull(a, tree_[p + 1], tree_[q]);
    }
    template <Op kind>
    void update(int l, int r, T v) {
        assert(0 <= l && l <= r && r <= n_);
        if (l < r) change<kind>(0, 0, n_, l, r, v);
    }

    Node query(Id p, int l, int r, int start, int end) {
        const Block& a = tree_[p];
        if (start <= l && r <= end) return read(a, r - l);
        if (a.lo == a.hi) {
            const int len = std::min(r, end) - std::max(l, start);
            return {Sum(Delta(a.lo) * len), a.lo, a.hi, len};
        }
        const int m = l + (r - l) / 2;
        const Id q = p + 2 * Id(m - l);
        push(p, q, m - l, r - m);
        if (end <= m) return query(p + 1, l, m, start, end);
        if (m <= start) return query(q, m, r, start, end);
        return join(query(p + 1, l, m, start, end), query(q, m, r, start, end));
    }

public:
    explicit SegmentTreeBeats(int n = 0, T x = T{})
        : n_(checked(n)), tree_(n ? Id(n) * 2 - 1 : 0) {
        if (n) fill(tree_[0], n, x);
    }
    explicit SegmentTreeBeats(const std::vector<T>& a)
        : n_(checked(a.size())), tree_(n_ ? Id(n_) * 2 - 1 : 0) {
        if (n_) build(0, 0, n_, a);
    }

    int size() const { return n_; }
    bool empty() const { return !n_; }
    void chmin(int l, int r, T x) { update<Op::Chmin>(l, r, x); }
    void chmax(int l, int r, T x) { update<Op::Chmax>(l, r, x); }
    void add(int l, int r, T x) { update<Op::Add>(l, r, x); }
    void assign(int l, int r, T x) { update<Op::Assign>(l, r, x); }
    void set(int i, T x) { assert(0 <= i && i < n_); assign(i, i + 1, x); }
    T get(int i) { assert(0 <= i && i < n_); return min(i, i + 1); }
    Node all_prod() const { return n_ ? read(tree_[0], n_) : Node{}; }
    Node prod(int l, int r) {
        assert(0 <= l && l <= r && r <= n_);
        return l < r ? query(0, 0, n_, l, r) : Node{};
    }
    Sum sum(int l, int r) { return prod(l, r).sum; }
    T min(int l, int r) { return prod(l, r).min; }
    T max(int l, int r) { return prod(l, r).max; }
};

#endif // SegmentTreeBeats_HPP
