#ifndef LazySegtree_HPP
#define LazySegtree_HPP

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <limits>
#include <optional>
#include <stdexcept>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

// 同じ定義を配列と HL 分解で使う。composition(f, g) は g の後に f。
// 同じメンバを持つ構造体を直接 LazySegtreeFor 等へ渡してもよい。
template <class Value, auto Op, auto Identity, class Update, auto Mapping, auto Composition,
          auto Id = nullptr>
struct LazyAction {
    using S = Value;
    using F = Update;
    static constexpr auto op = Op;
    static constexpr auto e = Identity;
    static constexpr auto mapping = Mapping;
    static constexpr auto composition = Composition;
    static constexpr auto id = Id;
};

namespace lazy_segtree_detail {

// 通常は未作用を別に表し、F の単位元・比較・既定構築を要求しない。
template <class A, class = void>
struct Tags {
    using F = typename A::F;
    using Tag = std::optional<F>;
    static Tag wrap(const F& f) { return Tag(std::in_place, f); }
    static const F& value(const Tag& f) { return *f; }
    static bool idle(const Tag& f) { return !f; }
    static void compose(Tag& old, const Tag& f) {
        if (old) *old = A::composition(*f, *old);
        else old = f;
    }
};

// 比較可能な単位作用を明示したときはフラグと合成時の分岐を省く。
template <class A>
struct Tags<A, std::enable_if_t<std::is_convertible_v<
        decltype(std::declval<const typename A::F&>() == A::id()), bool>>> {
    using F = typename A::F;
    struct Tag { F value = A::id(); };
    static Tag wrap(const F& f) { return {f}; }
    static const F& value(const Tag& f) { return f.value; }
    static bool idle(const Tag& f) { return f.value == A::id(); }
    static void compose(Tag& old, const Tag& f) {
        old.value = A::composition(f.value, old.value);
    }
};

// 非可換なパス積だけ逆順も保持する。区間長は節点に持たせない。
template <class Action, bool Directed = false>
struct Monoid : Tags<Action> {
    using S = typename Action::S;
    using F = typename Action::F;
    struct Forward { S forward = Action::e(); };
    struct Both { S forward = Action::e(), backward = Action::e(); };
    using Node = std::conditional_t<Directed, Both, Forward>;
    using Tag = typename Tags<Action>::Tag;
    static Node leaf(const S& x) {
        if constexpr (Directed) return {x, x};
        else return {x};
    }
    static Node merge(const Node& a, const Node& b) {
        if constexpr (Directed) {
            return {Action::op(a.forward, b.forward), Action::op(b.backward, a.backward)};
        } else {
            return {Action::op(a.forward, b.forward)};
        }
    }
    static S act(const F& f, const S& x, int len) {
        if constexpr (std::is_invocable_v<decltype(Action::mapping), const F&, const S&, int>)
            return Action::mapping(f, x, len);
        else
            return Action::mapping(f, x);
    }
    static void apply(Node& x, const Tag& f, int len) {
        const F& g = Tags<Action>::value(f);
        x.forward = act(g, x.forward, len);
        if constexpr (Directed)
            x.backward = len == 1 ? x.forward : act(g, x.backward, len);
    }
};

// 端点をまたぐ節点だけを降ろし、更新後も同じ経路だけを再計算する。
// 末尾の余白は単位元。列全体の操作は根だけで処理できる。
template <class Ops>
class Tree {
public:
    using Node = typename Ops::Node;
private:
    using Tag = typename Ops::Tag;
    using Id = unsigned;
    int n_, height_ = 0;
    // 保留中の作用があり得る最大の高さ。短い区間しか更新しないときに上段を飛ばす。
    int pending_height_ = 0;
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
    void apply(Id p, const Tag& f, int len) {
        Ops::apply(tree_[p], f, len);
        if (p < base_) Ops::compose(lazy_[p], f);
    }
    void push(Id p, int h) {
        if (Ops::idle(lazy_[p])) return;
        // p の担当は葉の添字で [p*2^h, (p+1)*2^h)。
        // 末尾が欠けた節点では実要素だけを数える。空の子には作用させない。
        const Id half = Id(1) << (h - 1);
        const Id remaining = base_ + n_ - (p << h);
        apply(2 * p, lazy_[p], std::min(half, remaining));
        if (remaining > half) apply(2 * p + 1, lazy_[p], std::min(half, remaining - half));
        lazy_[p] = Tag{};
    }
    // 更新で必ず pull し直す経路上の子には、作用の合成だけでよい。
    // 兄弟と、最後の 1 段の両方の子はそのまま使うため、積にも反映する。
    void descend_update(Id end, int from, int stop) {
        if (from <= stop) return;
        for (int h = from; h > stop + 1; --h) {
            const Id p = end >> h;
            if (Ops::idle(lazy_[p])) continue;
            const Id child = end >> (h - 1), other = child ^ 1;
            const Id begin = other << (h - 1), limit = base_ + n_;
            if (begin < limit) {
                Ops::apply(tree_[other], lazy_[p], std::min(Id(1) << (h - 1), limit - begin));
                Ops::compose(lazy_[other], lazy_[p]);
            }
            Ops::compose(lazy_[child], lazy_[p]);
            lazy_[p] = Tag{};
        }
        push(end >> (stop + 1), stop + 1);
    }
    Id expose(int i) {
        assert(0 <= i && i < n_);
        const Id p = base_ + i;
        descend_update(p, pending_height_, 0);
        return p;
    }
    void rebuild(Id p) {
        for (p >>= 1; p; p >>= 1) pull(p);
    }
    struct Paths { int left, right, split; };
    static int high_bit(Id x) {
#if defined(__GNUC__) || defined(__clang__)
        return std::numeric_limits<Id>::digits - 1 - __builtin_clz(x);
#else
        int h = 0;
        while (x >>= 1) ++h;
        return h;
#endif
    }
    static int split_height(Id l, Id r) {
        // 両端の葉の最上位の相違ビットは、最小共通祖先の子の高さ。
        // 区間が祖先全体なら長さのビットが 1 段上に立ち、祖先で止まる。
        // 1 点でも長さが 1 なので x は 0 にならない。
        return high_bit((l ^ (r - 1)) | (r - l));
    }
    Paths descend(Id l, Id r) {
        const int split = split_height(l, r);
        // 共通祖先は左の経路に含め、右は分岐後だけをたどる。
        // h > zeros(r) なら r >> h と (r - 1) >> h は等しい。
        const int a = std::min(zeros(l), split), b = zeros(r);
        descend_update(l, pending_height_, a);
        descend_update(r, std::min(pending_height_, split), b);
        return {a, b, split};
    }
    // 読み取りでは子へ書き戻さず、未伝播の作用を下から部分積にかける。
    // 祖先の作用ほど新しく、上るにつれ部分積に含まれる要素数も増える。
    void reflect(Id p, Node& x, int len) const {
        if (!Ops::idle(lazy_[p])) Ops::apply(x, lazy_[p], len);
    }
    template <bool Left>
    Node side(Id end, Id len, int split) const {
        int h = zeros(len);
        Id p = Left ? ((end - 1) >> h) + 1 : (end >> h) - 1;
        Node x = tree_[p];
        int used = 1 << h;
        for (; h < split; ++h) {
            if (Left ? !(p & 1) : (p & 1)) {
                if constexpr (Left) x = Ops::merge(x, tree_[p + 1]);
                else x = Ops::merge(tree_[p - 1], x);
                used += 1 << h;
            }
            p >>= 1;
            if (h < pending_height_) reflect(p, x, used);
        }
        return x;
    }
    Node fold(Id l, Id r) const {
        const int split = split_height(l, r);
        const Id mid = ((r - 1) >> split) << split;
        Node x = side<false>(r, r - mid, split);
        if (l != mid) x = Ops::merge(side<true>(l, mid - l, split), x);
        for (int h = split + 1; h <= pending_height_; ++h) reflect(l >> h, x, r - l);
        return x;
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
        tree_.resize(end + (end & 1), Node{});
        lazy_.resize(base_);
        for (int i = 0; i < n_; ++i) tree_[base_ + i] = Ops::leaf(init(i));
        for (Id i = (end - 1) / 2; i; --i) pull(i);
    }
    Node get_node(int i) const {
        assert(0 <= i && i < n_);
        const Id p = base_ + i;
        Node x = tree_[p];
        for (int h = 1; h <= pending_height_; ++h) reflect(p >> h, x, 1);
        return x;
    }
    template <class T>
    void set_leaf(int i, const T& x) {
        const Id p = expose(i);
        tree_[p] = Ops::leaf(x);
        rebuild(p);
    }
    void update_point(int i, const Tag& f) {
        assert(0 <= i && i < n_);
        if (Ops::idle(f)) return;
        const Id p = expose(i);
        Ops::apply(tree_[p], f, 1);
        rebuild(p);
    }
    void update(int l, int r, const Tag& f) {
        check(l, r);
        if (l == r || Ops::idle(f)) return;
        if (l == 0 && r == n_) {
            pending_height_ = height_;
            apply(1, f, n_);
            return;
        }
        if (r - l == 1) { update_point(l, f); return; }
        const Id left = base_ + l, right = base_ + r;
        // 末尾までなら、右端で分割せず最後の実要素を含む節点ごと使える。
        if (r == n_) {
            const int lo = zeros(left), hi = high_bit((l - 1) ^ (n_ - 1));
            descend_update(left, pending_height_, lo);
            pending_height_ = std::max(pending_height_, hi);
            for (Id mask = -left & ((Id(1) << hi) - 1); mask; mask &= mask - 1) {
                const int h = zeros(mask);
                apply(((left - 1) >> h) + 1, f, 1 << h);
            }
            const Id p = ((left - 1) >> hi) + 1;
            apply(p, f, right - (p << hi));
            rebuild(left >> lo);
            return;
        }
        const auto path = descend(left, right);
        // 左右の長さの立っているビット h ごとに、幅 2^h の節点を処理する。
        const Id mid = ((right - 1) >> path.split) << path.split;
        pending_height_ = std::max(pending_height_, high_bit((mid - left) | (right - mid)));
        for (Id len = mid - left; len; len &= len - 1) {
            const int h = zeros(len);
            apply(((left - 1) >> h) + 1, f, 1 << h);
        }
        for (Id len = right - mid; len; len &= len - 1) {
            const int h = zeros(len);
            apply((right >> h) - 1, f, 1 << h);
        }
        for (int h = path.right + 1; h <= path.split; ++h) pull(right >> h);
        rebuild(left >> path.left);
    }

    void reset() {
        pending_height_ = 0;
        std::fill(tree_.begin(), tree_.end(), Node{});
        std::fill(lazy_.begin(), lazy_.end(), Tag{});
    }
    template <class S>
    std::vector<S> materialize() {
        // 根から深さごとに一度だけ伝播する。取得後も引き続き更新可能。
        for (int h = pending_height_; h > 0; --h) {
            const Id last = (base_ + n_ - 1) >> h;
            for (Id p = base_ >> h; p <= last; ++p) push(p, h);
        }
        pending_height_ = 0;
        std::vector<S> a;
        a.reserve(n_);
        for (int i = 0; i < n_; ++i) a.push_back(tree_[base_ + i].forward);
        return a;
    }

public:
    int size() const { return n_; }
    bool empty() const { return n_ == 0; }
    Node all_prod() const { return tree_[1]; }
    Node prod(int l, int r) const {
        check(l, r);
        if (l == r) return {};
        if (l == 0 && r == n_) return all_prod();
        if (r - l == 1) return get_node(l);
        const Id i = base_ + l, j = base_ + r;
        return fold(i, j);
    }
    template <class F>
    int max_right(int l, F f) {
        assert(0 <= l && l <= n_ && f(Node{}));
        if (l == n_) return n_;
        const Id start = base_ + l;
        for (int h = pending_height_, stop = zeros(start); h > stop; --h) push(start >> h, h);
        Node acc{};
        Id mask = base_ - l;
        if (l) mask &= (Id(2) << high_bit((l - 1) ^ (n_ - 1))) - 1;
        for (; mask; mask &= mask - 1) {
            int h = zeros(mask);
            Id p = ((start - 1) >> h) + 1;
            Node next = Ops::merge(acc, tree_[p]);
            if (!f(next)) {
                while (h) {
                    push(p, h--);
                    p <<= 1;
                    next = Ops::merge(acc, tree_[p]);
                    if (f(next)) { ++p; acc = std::move(next); }
                }
                return static_cast<int>(p - base_);
            }
            acc = std::move(next);
        }
        return n_;
    }
    template <class F>
    int min_left(int r, F f) {
        assert(0 <= r && r <= n_ && f(Node{}));
        if (!r) return 0;
        const Id end = base_ + r;
        for (int h = pending_height_, stop = zeros(end); h > stop; --h) push(end >> h, h);
        Node acc{};
        for (Id mask = r; mask; mask &= mask - 1) {
            int h = zeros(mask);
            Id p = (end >> h) - 1;
            Node next = Ops::merge(tree_[p], acc);
            if (!f(next)) {
                while (h) {
                    push(p, h--);
                    p = p * 2 + 1;
                    next = Ops::merge(tree_[p], acc);
                    if (f(next)) { --p; acc = std::move(next); }
                }
                return static_cast<int>(p + 1 - base_);
            }
            acc = std::move(next);
        }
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
    static void apply(Node& a, const Tag& f, int) {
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
    static void apply(Node& x, const Tag& f, int) {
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
    static void apply(Node& a, Tag f, int) {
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

// op は左から右への積。mapping(f, x, len) または mapping(f, x) は
// 要素ごとの一様な作用を区間積に反映し、区間の連結と両立すること。
template <class Action>
class LazySegtreeFor : private lazy_segtree_detail::Tree<lazy_segtree_detail::Monoid<Action>> {
    using Ops = lazy_segtree_detail::Monoid<Action>;
    using Base = lazy_segtree_detail::Tree<Ops>;

protected:
    // 派生クラスから葉を直接生成し、初期化専用の配列を省く。
    template <class Init>
    LazySegtreeFor(std::in_place_t, std::size_t n, Init init) : Base(n, init) {}

public:
    using S = typename Action::S;
    using F = typename Action::F;
    using action_type = Action;

    LazySegtreeFor() : LazySegtreeFor(0) {}
    explicit LazySegtreeFor(int n) : LazySegtreeFor(n, Action::e()) {}
    LazySegtreeFor(int n, const S& x) : Base(n, [&](int) -> const S& { return x; }) {}
    explicit LazySegtreeFor(const std::vector<S>& a)
        : Base(a.size(), [&](int i) -> decltype(auto) { return a[i]; }) {}

    using Base::size;
    using Base::empty;
    void clear() { this->reset(); }
    S get(int i) const { return this->get_node(i).forward; }
    void set(int i, const S& x) { this->set_leaf(i, x); }
    void apply(int i, const F& f) { this->update_point(i, Ops::wrap(f)); }
    void apply(int l, int r, const F& f) { this->update(l, r, Ops::wrap(f)); }
    S prod(int l, int r) const { return Base::prod(l, r).forward; }
    S all_prod() const { return Base::all_prod().forward; }
    std::vector<S> to_vector() { return this->template materialize<S>(); }

    template <class Pred>
    int max_right(int l, Pred pred) {
        return Base::max_right(l, [&](const typename Ops::Node& x) { return pred(x.forward); });
    }
    template <auto pred>
    int max_right(int l) { return max_right(l, pred); }

    template <class Pred>
    int min_left(int r, Pred pred) {
        return Base::min_left(r, [&](const typename Ops::Node& x) { return pred(x.forward); });
    }
    template <auto pred>
    int min_left(int r) { return min_left(r, pred); }
};

template <class S, auto op, auto e, class F, auto mapping, auto composition, auto id = nullptr>
using LazySegtree = LazySegtreeFor<LazyAction<S, op, e, F, mapping, composition, id>>;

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
