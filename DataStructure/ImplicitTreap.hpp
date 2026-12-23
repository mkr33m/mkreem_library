#ifndef ImplicitTreap_HPP
#define ImplicitTreap_HPP

#include <cassert>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

namespace implicit_treap_detail {
template<class S, bool Commutative>
struct Backward {
    S backward;
    explicit Backward(const S& x) : backward(x) {}
};

template<class S>
struct Backward<S, true> {
    explicit Backward(const S&) {}
};

template<class F, auto id>
struct Lazy {
    F tag = id();
};

template<auto id>
struct Lazy<void, id> {};
} // namespace implicit_treap_detail

// op は左から右への積。作用は全要素に同じものを適用し、反転と可換とする。
// mapping(f, x, len) または mapping(f, x)、composition(f, g) は f ∘ g。
// 可換な op に限り Commutative = true で逆順の集計を省略できる。
template<class S, auto op, auto e, class F = void, auto mapping = nullptr,
         auto composition = nullptr, auto id = nullptr, bool Commutative = false>
class ImplicitTreap {
    using Backward = implicit_treap_detail::Backward<S, Commutative>;
    using Lazy = implicit_treap_detail::Lazy<F, id>;
    static constexpr bool lazy = !std::is_void_v<F>;
    // 作用なしのとき F& を宣言しないための内部型。
    struct NoAction {};
    using Action = std::conditional_t<lazy, F, NoAction>;

    struct Node : Backward, Lazy {
        std::uint64_t priority;
        int left = 0, right = 0, len;
        bool flipped = false, pending = false;
        S value, forward;

        Node(S x, std::uint64_t p, int n)
            : Backward(x), priority(p), len(n), value(x), forward(std::move(x)) {}
        const S& backward_prod() const {
            if constexpr (Commutative) return forward;
            else return this->backward;
        }
    };

    // 添字 0 は空。回収した部分木は根だけを連結し、必要時に子を取り出す。
    std::vector<Node> nodes_;
    int root_ = 0, spare_ = 0;
    std::uint64_t state_;

    static std::uint64_t seed() {
        return static_cast<std::uint64_t>(std::chrono::steady_clock::now().time_since_epoch().count());
    }
    std::uint64_t priority() {
        std::uint64_t z = (state_ += 0x9e3779b97f4a7c15ULL);
        z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
        z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
        return z ^ (z >> 31);
    }
    void recycle(int t) {
        if (t) {
            nodes_[t].len = spare_;
            spare_ = t;
        }
    }
    int make_node(S x) {
        if (!spare_) {
            const int t = int(nodes_.size());
            nodes_.emplace_back(std::move(x), priority(), 1);
            return t;
        }
        const int t = spare_;
        Node& v = nodes_[t];
        spare_ = v.len;
        recycle(v.left);
        recycle(v.right);
        v = Node(std::move(x), priority(), 1);
        return t;
    }
    void pull(int t) {
        Node& v = nodes_[t];
        const Node& a = nodes_[v.left];
        const Node& b = nodes_[v.right];
        v.len = a.len + b.len + 1;
        v.forward = v.left ? op(a.forward, v.value) : v.value;
        if (v.right) v.forward = op(v.forward, b.forward);
        if constexpr (!Commutative) {
            v.backward = v.right ? op(b.backward, v.value) : v.value;
            if (v.left) v.backward = op(v.backward, a.backward);
        }
    }
    void flip(int t) {
        Node& v = nodes_[t];
        if (v.len < 2) return;
        std::swap(v.left, v.right);
        if constexpr (!Commutative) std::swap(v.forward, v.backward);
        v.flipped = !v.flipped;
    }
    static S mapped(const Action& f, const S& x, int len) {
        if constexpr (std::is_invocable_v<decltype(mapping), const Action&, const S&, int>)
            return mapping(f, x, len);
        else return mapping(f, x);
    }
    void cover(int t, const Action& f) {
        Node& v = nodes_[t];
        v.value = mapped(f, v.value, 1);
        if (v.len == 1) {
            v.forward = v.value;
            if constexpr (!Commutative) v.backward = v.value;
            return;
        }
        v.forward = mapped(f, v.forward, v.len);
        if constexpr (!Commutative) v.backward = mapped(f, v.backward, v.len);
        v.tag = v.pending ? composition(f, v.tag) : f;
        v.pending = true;
    }
    void push(int t) {
        Node& v = nodes_[t];
        if (v.flipped) {
            flip(v.left);
            flip(v.right);
            v.flipped = false;
        }
        if constexpr (lazy) {
            if (v.pending) {
                if (v.left) cover(v.left, v.tag);
                if (v.right) cover(v.right, v.tag);
                v.pending = false;
            }
        }
    }

    std::pair<int, int> split(int t, int k) {
        if (!k) return {0, t};
        Node& v = nodes_[t];
        if (k == v.len) return {t, 0};
        push(t);
        const int n = nodes_[v.left].len;
        if (k <= n) {
            auto [a, b] = split(v.left, k);
            v.left = b;
            pull(t);
            return {a, t};
        }
        auto [a, b] = split(v.right, k - n - 1);
        v.right = a;
        pull(t);
        return {t, b};
    }
    int merge(int a, int b) {
        if (!a || !b) return a ? a : b;
        if (nodes_[a].priority > nodes_[b].priority) {
            push(a);
            nodes_[a].right = merge(nodes_[a].right, b);
            pull(a);
            return a;
        }
        push(b);
        nodes_[b].left = merge(a, nodes_[b].left);
        pull(b);
        return b;
    }
    // 挿入位置の探索と接合を一度の走査で行う。
    int insert_at(int t, int k, int x) {
        if (!t) return x;
        Node& v = nodes_[t];
        if (v.priority < nodes_[x].priority) {
            auto [a, b] = split(t, k);
            nodes_[x].left = a;
            nodes_[x].right = b;
            pull(x);
            return x;
        }
        push(t);
        const int n = nodes_[v.left].len;
        if (k <= n) v.left = insert_at(v.left, k, x);
        else v.right = insert_at(v.right, k - n - 1, x);
        pull(t);
        return t;
    }
    int erase_at(int t, int k) {
        push(t);
        Node& v = nodes_[t];
        const int n = nodes_[v.left].len;
        if (k == n) {
            const int joined = merge(v.left, v.right);
            v.left = v.right = 0;
            recycle(t);
            return joined;
        }
        if (k < n) v.left = erase_at(v.left, k);
        else v.right = erase_at(v.right, k - n - 1);
        pull(t);
        return t;
    }
    // 部分木をまたがない範囲では、上位の節点を分割する必要はない。
    int reverse_at(int t, int l, int r) {
        Node& v = nodes_[t];
        if (!l && r == v.len) {
            flip(t);
            return t;
        }
        push(t);
        const int n = nodes_[v.left].len;
        if (r <= n) v.left = reverse_at(v.left, l, r);
        else if (l > n) v.right = reverse_at(v.right, l - n - 1, r - n - 1);
        else {
            auto [a, b] = split(v.left, l);
            auto [c, d] = split(v.right, r - n - 1);
            // t がこの部分木で最高優先度なので、反転しても根は t のまま。
            flip(b);
            flip(c);
            v.left = merge(a, c);
            v.right = merge(b, d);
        }
        if constexpr (!Commutative) pull(t);
        return t;
    }
    void replace(int t, int k, const S& x) {
        push(t);
        Node& v = nodes_[t];
        const int n = nodes_[v.left].len;
        if (k < n) replace(v.left, k, x);
        else if (k == n) v.value = x;
        else replace(v.right, k - n - 1, x);
        pull(t);
    }
    // 区間積と区間作用は分割・接合せず、両端への経路だけをたどる。
    template<bool Reverse>
    S query(int t, int l, int r) {
        Node& v = nodes_[t];
        if (l == 0 && r == v.len) {
            if constexpr (Reverse) return v.backward_prod();
            else return v.forward;
        }
        push(t);
        const int n = nodes_[v.left].len;
        if (r <= n) return query<Reverse>(v.left, l, r);
        if (l > n) return query<Reverse>(v.right, l - n - 1, r - n - 1);
        S res = v.value;
        if (l < n) {
            S a = query<Reverse>(v.left, l, n);
            if constexpr (Reverse) res = op(res, a);
            else res = op(a, res);
        }
        if (r > n + 1) {
            S b = query<Reverse>(v.right, 0, r - n - 1);
            if constexpr (Reverse) res = op(b, res);
            else res = op(res, b);
        }
        return res;
    }
    void update(int t, int l, int r, const Action& f) {
        Node& v = nodes_[t];
        if (l == 0 && r == v.len) {
            cover(t, f);
            return;
        }
        push(t);
        const int n = nodes_[v.left].len;
        if (l < n) update(v.left, l, r < n ? r : n, f);
        if (l <= n && n < r) v.value = mapped(f, v.value, 1);
        if (r > n + 1) update(v.right, l > n ? l - n - 1 : 0, r - n - 1, f);
        pull(t);
    }
    int build(const std::vector<S>& values) {
        // Cartesian tree の右端の経路から外れた時点で集計を確定する。
        std::vector<int> path;
        path.reserve(64);
        for (const auto& x : values) {
            const int t = make_node(x);
            while (!path.empty() && nodes_[path.back()].priority < nodes_[t].priority) {
                pull(path.back());
                nodes_[t].left = path.back();
                path.pop_back();
            }
            if (!path.empty()) nodes_[path.back()].right = t;
            path.push_back(t);
        }
        for (auto it = path.rbegin(); it != path.rend(); ++it) pull(*it);
        return path.empty() ? 0 : path.front();
    }
    void collect(int t, std::vector<S>& dst) {
        if (!t) return;
        push(t);
        const Node& v = nodes_[t];
        collect(v.left, dst);
        dst.push_back(v.value);
        collect(v.right, dst);
    }
    void check_growth(std::size_t n) const {
        if (n > static_cast<std::size_t>(std::numeric_limits<int>::max() - size()))
            throw std::length_error("ImplicitTreap: too many elements");
    }

public:
    ImplicitTreap() : state_(seed()) { nodes_.emplace_back(e(), 0, 0); }
    explicit ImplicitTreap(const std::vector<S>& a, std::uint64_t random_seed = seed())
        : state_(random_seed) {
        if (a.size() > static_cast<std::size_t>(std::numeric_limits<int>::max()))
            throw std::length_error("ImplicitTreap: too many elements");
        nodes_.reserve(a.size() + 1);
        nodes_.emplace_back(e(), 0, 0);
        root_ = build(a);
    }
    int size() const { return nodes_[root_].len; }
    bool empty() const { return root_ == 0; }
    void reserve(int n) {
        assert(n >= 0);
        nodes_.reserve(static_cast<std::size_t>(n) + 1);
    }
    void clear() { recycle(root_); root_ = 0; }
    void insert(int i, S x) {
        assert(0 <= i && i <= size());
        check_growth(1);
        root_ = insert_at(root_, i, make_node(std::move(x)));
    }
    void insert(int i, const std::vector<S>& a) {
        assert(0 <= i && i <= size());
        if (a.empty()) return;
        check_growth(a.size());
        const int t = build(a);
        auto [left, right] = split(root_, i);
        root_ = merge(merge(left, t), right);
    }
    void erase(int i) {
        assert(0 <= i && i < size());
        root_ = erase_at(root_, i);
    }
    void erase(int l, int r) {
        assert(0 <= l && l <= r && r <= size());
        if (l == r) return;
        if (l + 1 == r) return erase(l);
        auto [a, bc] = split(root_, l);
        auto [b, c] = split(bc, r - l);
        recycle(b);
        root_ = merge(a, c);
    }
    void push_front(S x) { insert(0, std::move(x)); }
    void push_back(S x) { insert(size(), std::move(x)); }
    void pop_front() { erase(0); }
    void pop_back() { erase(size() - 1); }
    S get(int i) {
        assert(0 <= i && i < size());
        int t = root_;
        for (;;) {
            const Node& v = nodes_[t];
            const int n = nodes_[v.left].len;
            if (i == n) return v.value;
            push(t);
            t = i < n ? v.left : v.right;
            if (i > n) i -= n + 1;
        }
    }
    void set(int i, const S& x) {
        assert(0 <= i && i < size());
        replace(root_, i, x);
    }
    S all_prod() const { return nodes_[root_].forward; }
    S prod(int l, int r) {
        assert(0 <= l && l <= r && r <= size());
        return l == r ? e() : query<false>(root_, l, r);
    }
    S prod_reverse(int l, int r) {
        assert(0 <= l && l <= r && r <= size());
        return l == r ? e() : query<!Commutative>(root_, l, r);
    }
    void apply(int l, int r, const Action& f) {
        static_assert(lazy, "ImplicitTreap::apply requires a mapping");
        assert(0 <= l && l <= r && r <= size());
        if (l != r) update(root_, l, r, f);
    }
    void reverse(int l, int r) {
        assert(0 <= l && l <= r && r <= size());
        if (r - l < 2) return;
        root_ = reverse_at(root_, l, r);
    }
    // [l,m) と [m,r) の順を交換する（std::rotate と同じ向き）。
    void rotate(int l, int m, int r) {
        assert(0 <= l && l <= m && m <= r && r <= size());
        if (l == m || m == r) return;
        auto [a, bcd] = split(root_, l);
        auto [b, cd] = split(bcd, m - l);
        auto [c, d] = split(cd, r - m);
        root_ = merge(merge(a, c), merge(b, d));
    }
    std::vector<S> to_vector() {
        std::vector<S> result;
        result.reserve(size());
        collect(root_, result);
        return result;
    }
};

#endif // ImplicitTreap_HPP
