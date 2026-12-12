#ifndef EditableRollingHash_HPP
#define EditableRollingHash_HPP

#include "detail/rolling_hash_core.hpp"

// Implicit Treap。添字 0 は空部分木。節点は連続領域に置いて再利用する。
template<class T = char, int K = 1>
class BasicEditableRollingHash
    : public rolling_hash_detail::RangeQueries<BasicEditableRollingHash<T, K>, T, K> {
    using A = rolling_hash_detail::Arithmetic<K>;
    using H = typename A::H;
    using Word = rolling_hash_detail::Word;
    using Ctx = RollingHashContext<K>;
    using Input = rolling_hash_detail::Input<T>;
    struct Node {
        H f{}, g{};
        Word priority = 0;
        int left = 0, right = 0, len = 0;
        T x{};
        bool flipped = false, uniform = false;
    };
    Ctx ctx_;
    H geometric_;
    std::vector<Node> pool_{Node{}};
    std::vector<int> spare_;
    int root_ = 0;
    Word state_ = rolling_hash_detail::random_seed();

    H code(T x) const { return A::template encode<T>(x, ctx_.base()); }
    H run(T x, int len) const {
        // x (B^len - 1) / (B - 1)
        return A::mul(A::mul(code(x), geometric_), A::sub(ctx_.powers()[len], A::fill(1)));
    }
    void recycle(int u) {
        if (u) spare_.push_back(u);
    }
    int make_node(T x) {
        int u;
        if (spare_.empty()) {
            u = rolling_hash_detail::length(pool_.size());
            pool_.emplace_back();
        } else {
            // 削除時には根だけを積み、次に必要な節点だけを切り離す。
            u = spare_.back();
            spare_.pop_back();
            recycle(pool_[u].left);
            recycle(pool_[u].right);
        }
        const H h = code(x);
        state_ += 0x9e3779b97f4a7c15ULL;
        pool_[u] = Node{h, h, rolling_hash_detail::mix(state_), 0, 0, 1, x};
        return u;
    }
    void pull(int u) {
        Node& v = pool_[u];
        const Node& a = pool_[v.left];
        const Node& b = pool_[v.right];
        const auto& p = ctx_.powers();
        v.len = a.len + 1 + b.len;
        const H h = code(v.x);
        v.f = A::add(A::mul(A::add(A::mul(a.f, ctx_.base()), h), p[b.len]), b.f);
        v.g = A::add(A::mul(A::add(A::mul(b.g, ctx_.base()), h), p[a.len]), a.g);
    }
    void fill_node(int u, T x) {
        if (!u) return;
        Node& v = pool_[u];
        v.x = x;
        v.f = v.g = run(x, v.len);
        v.uniform = true;
        v.flipped = false;
    }
    void flip(int u) {
        if (!u || pool_[u].uniform) return;
        Node& v = pool_[u];
        std::swap(v.left, v.right);
        std::swap(v.f, v.g);
        v.flipped = !v.flipped;
    }
    void push(int u) {
        Node& v = pool_[u];
        if (v.uniform) {
            fill_node(v.left, v.x);
            fill_node(v.right, v.x);
            v.uniform = false;
        }
        if (v.flipped) {
            flip(v.left);
            flip(v.right);
            v.flipped = false;
        }
    }
    std::pair<int, int> split(int u, int k) {
        if (k == 0) return {0, u};
        if (k == pool_[u].len) return {u, 0};
        push(u);
        Node& v = pool_[u];
        const int n = pool_[v.left].len;
        if (k <= n) {
            const auto [a, b] = split(v.left, k);
            v.left = b;
            pull(u);
            return {a, u};
        }
        const auto [a, b] = split(v.right, k - n - 1);
        v.right = a;
        pull(u);
        return {u, b};
    }
    int merge(int a, int b) {
        if (!a || !b) return a ? a : b;
        if (pool_[a].priority > pool_[b].priority) {
            push(a);
            pool_[a].right = merge(pool_[a].right, b);
            pull(a);
            return a;
        }
        push(b);
        pool_[b].left = merge(a, pool_[b].left);
        pull(b);
        return b;
    }
    int build(Input s) {
        // Cartesian tree の右端の経路だけを保持する線形構築。
        std::vector<int> path;
        for (T x : s) {
            const int u = make_node(x);
            while (!path.empty() && pool_[path.back()].priority < pool_[u].priority) {
                pull(path.back());
                pool_[u].left = path.back();
                path.pop_back();
            }
            if (!path.empty()) pool_[path.back()].right = u;
            path.push_back(u);
        }
        for (auto it = path.rbegin(); it != path.rend(); ++it) pull(*it);
        return path.empty() ? 0 : path.front();
    }
    template<class F>
    void edit(int l, int r, F change) {
        rolling_hash_detail::check_range(l, r, size());
        if (l == r) return;
        const auto [a, bc] = split(root_, l);
        const auto [b, c] = split(bc, r - l);
        root_ = merge(a, merge(change(b), c));
    }

    // 読み取りでは木を分割せず、反転フラグを引き回す。
    H query(int u, int l, int r, bool rev) const {
        const Node& v = pool_[u];
        if (l == r) return H{};
        if (l == 0 && r == v.len) return rev ? v.g : v.f;
        if (v.uniform) return run(v.x, r - l);
        const int a = rev ? v.right : v.left, b = rev ? v.left : v.right;
        const int n = pool_[a].len;
        const bool child_rev = rev != v.flipped;
        if (r <= n) return query(a, l, r, child_rev);
        if (l > n) return query(b, l - n - 1, r - n - 1, child_rev);
        H ans = code(v.x);
        if (l < n) ans = A::add(A::mul(query(a, l, n, child_rev), ctx_.base()), ans);
        if (r > n + 1) {
            const int k = r - n - 1;
            ans = A::add(A::mul(ans, ctx_.powers()[k]), query(b, 0, k, child_rev));
        }
        return ans;
    }
    void insert_tree(int i, int u) {
        const auto [a, b] = split(root_, i);
        root_ = merge(merge(a, u), b);
    }

public:
    explicit BasicEditableRollingHash(Ctx ctx = {})
        : ctx_(std::move(ctx)),
          geometric_(A::power(A::sub(ctx_.base(), A::fill(1)), rolling_hash_detail::mod - 2)) {}
    explicit BasicEditableRollingHash(Input s, Ctx ctx = {}) : BasicEditableRollingHash(std::move(ctx)) {
        reserve(rolling_hash_detail::length(s.size()));
        root_ = build(s);
    }
    void reserve(int n) {
        assert(n >= 0);
        pool_.reserve(static_cast<std::size_t>(n) + 1);
        ctx_.prepare(n, false);
    }
    const Ctx& context() const { return ctx_; }
    int size() const { return pool_[root_].len; }
    H all_hash() const { return pool_[root_].f; }
    H get(int l, int r) const {
        rolling_hash_detail::check_range(l, r, size());
        return query(root_, l, r, false);
    }
    H get_reversed(int l, int r) const {
        rolling_hash_detail::check_range(l, r, size());
        return query(root_, size() - r, size() - l, true);
    }
    T at(int i) const {
        assert(0 <= i && i < size());
        bool rev = false;
        int u = root_;
        for (;;) {
            const Node& v = pool_[u];
            const int a = rev ? v.right : v.left;
            const int n = pool_[a].len;
            if (v.uniform || n == i) return v.x;
            u = i < n ? a : (rev ? v.left : v.right);
            if (i > n) i -= n + 1;
            rev = rev != v.flipped;
        }
    }
    void insert(int i, T x) {
        rolling_hash_detail::check_range(0, i, size());
        if (size() == INT_MAX) throw std::length_error("rolling hash insert");
        ctx_.prepare(size() + 1, false);
        insert_tree(i, make_node(x));
    }
    void insert(int i, Input s) {
        rolling_hash_detail::check_range(0, i, size());
        const int m = rolling_hash_detail::length(s.size());
        if (m > INT_MAX - size()) throw std::length_error("rolling hash insert");
        ctx_.prepare(size() + m, false);
        insert_tree(i, build(s));
    }
    void erase(int l, int r) { edit(l, r, [&](int u) { recycle(u); return 0; }); }
    void reverse(int l, int r) { edit(l, r, [&](int u) { flip(u); return u; }); }
    void assign(int l, int r, T x) { edit(l, r, [&](int u) { fill_node(u, x); return u; }); }
    void set(int i, T x) {
        assert(0 <= i && i < size());
        assign(i, i + 1, x);
    }
    void clear() { recycle(root_); root_ = 0; }
};

using EditableRollingHash = BasicEditableRollingHash<>;
using DoubleEditableRollingHash = BasicEditableRollingHash<char, 2>;

#endif // EditableRollingHash_HPP
