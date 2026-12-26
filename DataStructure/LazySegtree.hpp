#ifndef LazySegtree_HPP
#define LazySegtree_HPP

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

namespace lazy_segtree_detail {

// 端点をまたぐ節点だけを降ろし、更新後も同じ経路だけを再計算する。
// 3 種類とも長さ 0 の節点は単位元。列全体の操作は根だけで処理できる。
template <class Ops>
class Tree {
public:
    using Node = typename Ops::Node;
private:
    using Tag = typename Ops::Tag;
    using Id = unsigned;
    int n_, height_ = 0;
    Id base_ = 1;
    std::vector<Node> tree_;
    std::vector<Tag> lazy_;

    static int zeros(Id x) {
#if defined(__GNUC__) || defined(__clang__)
        return __builtin_ctz(x);
#else
        int k = 0;
        for (int d = 16; d; d >>= 1) {
            if (!(x & ((Id(1) << d) - 1))) { k += d; x >>= d; }
        }
        return k;
#endif
    }

    void pull(Id p) { tree_[p] = Ops::merge(tree_[p * 2], tree_[p * 2 + 1]); }
    void apply(Id p, const Tag& f) {
        Ops::apply(tree_[p], f);
        if (p < base_) Ops::compose(lazy_[p], f);
    }
    void push(Id p) {
        if (Ops::idle(lazy_[p])) return;
        apply(2 * p, lazy_[p]);
        if (tree_[2 * p + 1].len) apply(2 * p + 1, lazy_[p]);
        lazy_[p] = Tag{};
    }
    struct Paths { int left, right, split; };
    Paths descend(Id l, Id r) {
        // 両端の葉の最上位の相違ビットは、最小共通祖先の子の高さ。
        // 区間が祖先全体なら長さのビットが 1 段上に立ち、祖先で止まる。
        // 1 点でも長さが 1 なので x は 0 にならない。
        Id x = (l ^ (r - 1)) | (r - l);
#if defined(__GNUC__) || defined(__clang__)
        const int split = std::numeric_limits<Id>::digits - 1 - __builtin_clz(x);
#else
        int split = 0;
        while (x >>= 1) ++split;
#endif
        // 共通祖先は左の経路に含め、右は分岐後だけをたどる。
        // h > zeros(r) なら r >> h と (r - 1) >> h は等しい。
        const int a = std::min(zeros(l), split), b = zeros(r);
        for (int h = height_; h > a; --h) push(l >> h);
        for (int h = split; h > b; --h) push(r >> h);
        return {a, b, split};
    }
    template <class Left, class Right>
    static void cover(Id l, Id r, int split, Left left, Right right) {
        // 分岐点の左右をそれぞれ端から列挙する。1 節点で覆えるときは mid == l。
        // 各長さの立っているビット h に対し、左は l を幅 2^h で切り上げた
        // 位置から、右は r を同じ幅で切り下げた位置までの節点を使う。
        const Id mid = ((r - 1) >> split) << split;
        for (Id len = mid - l; len; len &= len - 1) left(((l - 1) >> zeros(len)) + 1);
        for (Id len = r - mid; len; len &= len - 1) right((r >> zeros(len)) - 1);
    }
    void check(int l, int r) const {
        assert(0 <= l && l <= r && r <= n_);
        (void)l; (void)r;
    }

protected:
    template <class Init>
    Tree(std::size_t n, Init init) {
        if (n > (Id(1) << 30)) throw std::length_error("LazySegtree: invalid size");
        n_ = static_cast<int>(n);
        while (base_ < n) { base_ *= 2; ++height_; }
        // 末尾の葉は、実データと再計算時に参照する兄弟だけを確保する。
        const Id end = base_ + n_;
        tree_.resize(end + (end & 1));
        lazy_.resize(base_);
        for (int i = 0; i < n_; ++i) tree_[base_ + i] = Ops::leaf(init(i));
        for (Id i = (end - 1) / 2; i; --i) pull(i);
    }
    void update(int l, int r, const Tag& f) {
        check(l, r);
        if (l == r || Ops::idle(f)) return;
        if (l == 0 && r == n_) { apply(1, f); return; }
        const Id left = base_ + l, right = base_ + r;
        const auto path = descend(left, right);
        auto act = [&](Id p) { apply(p, f); };
        cover(left, right, path.split, act, act);
        for (int h = path.right + 1; h <= path.split; ++h) pull(right >> h);
        for (Id p = left >> path.left; p > 1; p >>= 1) pull(p >> 1);
    }

public:
    int size() const { return n_; }
    bool empty() const { return n_ == 0; }
    Node all_prod() const { return tree_[1]; }
    Node prod(int l, int r) {
        check(l, r);
        if (l == r) return {};
        if (l == 0 && r == n_) return all_prod();
        const Id i = base_ + l, j = base_ + r;
        const auto path = descend(i, j);
        Node x{}, y{};
        cover(i, j, path.split,
              [&](Id p) { x = Ops::merge(x, tree_[p]); },
              [&](Id p) { y = Ops::merge(tree_[p], y); });
        return Ops::merge(x, y);
    }
    template <class F>
    int max_right(int l, F f) {
        assert(0 <= l && l <= n_ && f(Node{}));
        if (l == n_) return n_;
        Id p = base_ + l;
        for (int h = height_; h > 0; --h) push(p >> h);
        Node acc{};
        do {
            p >>= zeros(p);
            Node next = Ops::merge(acc, tree_[p]);
            if (!f(next)) {
                while (p < base_) {
                    push(p);
                    p <<= 1;
                    next = Ops::merge(acc, tree_[p]);
                    if (f(next)) { ++p; acc = next; }
                }
                return static_cast<int>(p - base_);
            }
            acc = next;
            ++p;
        } while (p & (p - 1));
        return n_;
    }
    template <class F>
    int min_left(int r, F f) {
        assert(0 <= r && r <= n_ && f(Node{}));
        if (!r) return 0;
        Id p = base_ + r;
        for (int h = height_; h > 0; --h) push((p - 1) >> h);
        Node acc{};
        do {
            --p;
            while (p > 1 && (p & 1)) p >>= 1;
            Node next = Ops::merge(tree_[p], acc);
            if (!f(next)) {
                while (p < base_) {
                    push(p);
                    p = p * 2 + 1;
                    next = Ops::merge(tree_[p], acc);
                    if (f(next)) { --p; acc = next; }
                }
                return static_cast<int>(p + 1 - base_);
            }
            acc = next;
        } while (p & (p - 1));
        return 0;
    }
};

template <class T>
using Wide = std::conditional_t<std::is_integral_v<T> && sizeof(T) <= 8,
    std::conditional_t<std::is_unsigned_v<T>, unsigned __int128, __int128>, T>;

template <class T, class Sum>
struct AddSet {
    using W = Wide<T>;
    struct Node {
        Sum sum{};
        T min = std::numeric_limits<T>::max(), max = std::numeric_limits<T>::lowest();
        int len = 0;
    };
    // 同じ区間への加算を蓄積する途中で、差分だけが T を超える場合に備える。
    struct Tag { W value{}; bool assign = false; };
    static bool idle(const Tag& f) { return !f.assign && f.value == W(0); }
    static Node leaf(T x) { return {Sum(x), x, x, 1}; }
    static Node merge(const Node& a, const Node& b) {
        return {Sum(a.sum + b.sum), std::min(a.min, b.min), std::max(a.max, b.max), a.len + b.len};
    }
    static void apply(Node& a, const Tag& f) {
        if (f.assign) {
            a.min = a.max = T(f.value);
            a.sum = Sum(f.value * a.len);
        } else {
            a.min = T(a.min + f.value);
            a.max = T(a.max + f.value);
            a.sum = Sum(a.sum + f.value * a.len);
        }
    }
    static void compose(Tag& old, const Tag& f) {
        if (f.assign) old = f;
        else old.value += f.value;
    }
};

template <class T>
struct Affine {
    using W = Wide<T>;
    struct Node { T sum{}; int len = 0; };
    struct Tag { T a = T(1), b = T(0); };
    static bool idle(const Tag& f) { return f.a == T(1) && f.b == T(0); }
    static Node leaf(T x) { return {x, 1}; }
    static Node merge(const Node& a, const Node& b) { return {T(a.sum + b.sum), a.len + b.len}; }
    static void apply(Node& x, const Tag& f) {
        x.sum = T(W(f.a) * x.sum + W(f.b) * x.len);
    }
    static void compose(Tag& old, const Tag& f) {
        old = {T(W(f.a) * old.a), T(W(f.a) * old.b + f.b)};
    }
};

struct Flip {
    struct Node {
        long long inversions = 0;
        int len = 0, ones = 0;
        int prefix[2]{}, suffix[2]{}, longest[2]{};
    };
    // 0: 何もしない、1: 反転、2: 0 に代入、3: 1 に代入
    using Tag = unsigned char;
    static bool idle(Tag f) { return !f; }
    static Node uniform(int n, int b) {
        assert(b == 0 || b == 1);
        Node a;
        a.len = n;
        a.ones = b ? n : 0;
        a.prefix[b] = a.suffix[b] = a.longest[b] = n;
        return a;
    }
    static Node leaf(int b) { return uniform(1, b); }
    static Node merge(const Node& a, const Node& b) {
        if (!a.len) return b;
        if (!b.len) return a;
        Node c;
        c.len = a.len + b.len;
        c.ones = a.ones + b.ones;
        c.inversions = a.inversions + b.inversions + 1LL * a.ones * (b.len - b.ones);
        for (int i = 0; i < 2; ++i) {
            c.prefix[i] = a.prefix[i] + (a.prefix[i] == a.len ? b.prefix[i] : 0);
            c.suffix[i] = b.suffix[i] + (b.suffix[i] == b.len ? a.suffix[i] : 0);
            c.longest[i] = std::max(std::max(a.longest[i], b.longest[i]), a.suffix[i] + b.prefix[i]);
        }
        return c;
    }
    static void apply(Node& a, Tag f) {
        if (f >= 2) { a = uniform(a.len, f & 1); return; }
        a.inversions = 1LL * a.ones * (a.len - a.ones) - a.inversions;
        a.ones = a.len - a.ones;
        std::swap(a.prefix[0], a.prefix[1]);
        std::swap(a.suffix[0], a.suffix[1]);
        std::swap(a.longest[0], a.longest[1]);
    }
    static void compose(Tag& old, Tag f) { old = f >= 2 ? f : Tag(old ^ f); }
};

} // namespace lazy_segtree_detail

// 値は T、各区間の和は Sum に収まること。区間代入と区間加算を混在できる。
template <class T = long long, class Sum = std::conditional_t<
    std::is_integral_v<T> && sizeof(T) <= 4, long long, T>>
class RangeAddSetSum : public lazy_segtree_detail::Tree<lazy_segtree_detail::AddSet<T, Sum>> {
    using Base = lazy_segtree_detail::Tree<lazy_segtree_detail::AddSet<T, Sum>>;
public:
    explicit RangeAddSetSum(int n = 0, T value = T{}) : Base(n, [value](int) { return value; }) {}
    explicit RangeAddSetSum(const std::vector<T>& a) : Base(a.size(), [&](int i) { return a[i]; }) {}
    void add(int l, int r, T x) { this->update(l, r, {x, false}); }
    void assign(int l, int r, T x) { this->update(l, r, {x, true}); }
    void set(int i, T x) { assert(0 <= i && i < this->size()); assign(i, i + 1, x); }
    T get(int i) { assert(0 <= i && i < this->size()); return this->prod(i, i + 1).min; }
    Sum sum(int l, int r) { return this->prod(l, r).sum; }
    T min(int l, int r) { return this->prod(l, r).min; }
    T max(int l, int r) { return this->prod(l, r).max; }
};

// 値 x に x ← ax+b を作用させる。modint でも使用可能。
template <class T>
class RangeAffineSum : public lazy_segtree_detail::Tree<lazy_segtree_detail::Affine<T>> {
    using Base = lazy_segtree_detail::Tree<lazy_segtree_detail::Affine<T>>;
public:
    explicit RangeAffineSum(int n = 0, T value = T{}) : Base(n, [value](int) { return value; }) {}
    explicit RangeAffineSum(const std::vector<T>& a) : Base(a.size(), [&](int i) { return a[i]; }) {}
    void apply(int l, int r, T a, T b) { this->update(l, r, {a, b}); }
    void add(int l, int r, T x) { apply(l, r, T(1), x); }
    void assign(int l, int r, T x) { apply(l, r, T(0), x); }
    void multiply(int l, int r, T x) { apply(l, r, x, T(0)); }
    void set(int i, T x) { assert(0 <= i && i < this->size()); assign(i, i + 1, x); }
    T get(int i) { assert(0 <= i && i < this->size()); return sum(i, i + 1); }
    T sum(int l, int r) { return this->prod(l, r).sum; }
};

class RangeFlip : public lazy_segtree_detail::Tree<lazy_segtree_detail::Flip> {
    using Base = lazy_segtree_detail::Tree<lazy_segtree_detail::Flip>;
public:
    explicit RangeFlip(int n = 0, int b = 0) : Base(n, [b](int) { return b; }) {}
    explicit RangeFlip(std::string_view s) : Base(s.size(), [&](int i) { return s[i] - '0'; }) {}
    template <class T>
    explicit RangeFlip(const std::vector<T>& a) : Base(a.size(), [&](int i) { return int(a[i]); }) {}
    void flip(int l, int r) { this->update(l, r, 1); }
    void assign(int l, int r, int b) {
        assert(b == 0 || b == 1);
        this->update(l, r, static_cast<unsigned char>(2 + b));
    }
    void set(int i, int b) { assert(0 <= i && i < this->size()); assign(i, i + 1, b); }
    int get(int i) { assert(0 <= i && i < this->size()); return ones(i, i + 1); }
    int ones(int l, int r) { return prod(l, r).ones; }
    long long inversions(int l, int r) { return prod(l, r).inversions; }
    int longest(int l, int r, int b = 1) {
        assert(b == 0 || b == 1);
        return prod(l, r).longest[b];
    }
};

#endif // LazySegtree_HPP
