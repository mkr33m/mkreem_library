#ifndef FenwickTree_HPP
#define FenwickTree_HPP

#include "detail/Periodic.hpp"
#include <cassert>
#include <cstddef>
#include <limits>
#include <type_traits>
#include <vector>

namespace fenwick_detail {
template<class T>
inline constexpr bool is_int128_v =
#ifdef __SIZEOF_INT128__
    std::is_same_v<std::remove_cv_t<T>, __int128> ||
    std::is_same_v<std::remove_cv_t<T>, unsigned __int128>;
#else
    false;
#endif

template<class T, bool = std::is_integral_v<T>>
struct Storage { using type = T; };
template<class T>
struct Storage<T, true> {
    // short 同士を掛ける際の int への暗黙の昇格も避ける。
    using type = std::conditional_t<(sizeof(T) < sizeof(unsigned)), unsigned, std::make_unsigned_t<T>>;
};
#ifdef __SIZEOF_INT128__
template<class T> using Value = std::conditional_t<std::is_same_v<T, __int128>,
    unsigned __int128, typename Storage<T>::type>;
#else
template<class T> using Value = typename Storage<T>::type;
#endif

inline int checked_size(std::size_t n) {
    assert(n <= static_cast<std::size_t>(std::numeric_limits<int>::max()));
    return static_cast<int>(n);
}
inline unsigned top_bit(unsigned n) {
    return n ? 1u << (std::numeric_limits<unsigned>::digits - 1 - __builtin_clz(n)) : 0;
}
} // namespace fenwick_detail

template<class T>
class FenwickTree {
    using U = fenwick_detail::Value<T>;
    int n;
    std::vector<U> tree;

    // 2 の冪の倍数に集中するアクセスを異なるキャッシュセットに分散する。
    static constexpr bool padded = std::is_integral_v<U> || fenwick_detail::is_int128_v<U>;
    static constexpr unsigned block_size = 1024;
    static constexpr unsigned slot(unsigned i) {
        if constexpr (padded) return i + i / block_size;
        return i;
    }
    static std::vector<U> initial_data(const std::vector<T>& a) {
        if constexpr (padded) return std::vector<U>(slot(static_cast<unsigned>(a.size())));
        return std::vector<U>(a.begin(), a.end());
    }

    template<bool Strict>
    int bound(T x) const {
        unsigned pos = 0;
        U sum{};
        for (unsigned d = fenwick_detail::top_bit(n); d; d >>= 1) {
            unsigned next = pos + d;
            if (next > static_cast<unsigned>(n)) continue;
            U y = sum + tree[slot(next - 1)];
            if (Strict ? !(x < T(y)) : T(y) < x) {
                sum = y;
                pos = next;
            }
        }
        return static_cast<int>(pos);
    }

public:
    explicit FenwickTree(int n = 0) : n(n), tree((assert(n >= 0), slot(n))) {}
    explicit FenwickTree(const std::vector<T>& a)
        : n(fenwick_detail::checked_size(a.size())), tree(initial_data(a)) {
        for (unsigned i = 0; i < static_cast<unsigned>(n); ++i) {
            if constexpr (padded) tree[slot(i)] += U(a[i]);
            unsigned j = i | (i + 1);
            if (j < static_cast<unsigned>(n)) tree[slot(j)] += tree[slot(i)];
        }
    }

    int size() const { return n; }
    bool empty() const { return n == 0; }
    void add(int i, T x) {
        assert(0 <= i && i < n);
        for (unsigned p = i; p < static_cast<unsigned>(n); p |= p + 1) tree[slot(p)] += U(x);
    }
    T sum(int r) const {
        assert(0 <= r && r <= n);
        U s{};
        for (unsigned i = r; i; i &= i - 1) s += tree[slot(i - 1)];
        return T(s);
    }
    T sum(int l, int r) const {
        assert(0 <= l && l <= r && r <= n);
        U s{};
        unsigned i = l, j = r;
        // j が初めて i 以下になると、j は両端の共通祖先。
        while (i < j) {
            s += tree[slot(j - 1)];
            j &= j - 1;
        }
        while (i != j) {
            s -= tree[slot(i - 1)];
            i &= i - 1;
        }
        return T(s);
    }
    T get(int i) const {
        assert(0 <= i && i < n);
        U s = tree[slot(i)];
        unsigned left = unsigned(i) & (unsigned(i) + 1);
        for (unsigned p = i; p > left; p &= p - 1) s -= tree[slot(p - 1)];
        return T(s);
    }
    void set(int i, T x) { add(i, T(U(x) - U(get(i)))); }
    T all_sum() const { return sum(n); }

    // 非負列専用。sum(i + 1) >= x, > x となる最小の i。なければ n。
    int lower_bound(T x) const { return bound<false>(x); }
    int upper_bound(T x) const { return bound<true>(x); }
    std::vector<T> to_vector() const {
        auto a = tree;
        if constexpr (padded) {
            for (unsigned i = block_size; i < static_cast<unsigned>(n); ++i) a[i] = a[slot(i)];
            a.resize(n);
        }
        for (unsigned i = n; i-- > 0;) {
            unsigned j = i | (i + 1);
            if (j < a.size()) a[j] -= a[i];
        }
        return std::vector<T>(a.begin(), a.end());
    }
};

template<class T>
class RangeAddFenwick {
    using U = fenwick_detail::Value<T>;
    struct Node {
        U diff{}, weighted{};
        void add(const Node& x) {
            diff += x.diff;
            weighted += x.weighted;
        }
    };
    int n;
    std::vector<Node> tree;

    void change(unsigned i, U x) {
        Node d{x, U(x * U(i))};
        for (; i < tree.size(); i |= i + 1) tree[i].add(d);
    }
    Node prefix(int r) const {
        Node s;
        for (unsigned i = r; i; i &= i - 1) s.add(tree[i - 1]);
        return s;
    }

public:
    explicit RangeAddFenwick(int n = 0) : n(n), tree((assert(n >= 0), n)) {}
    explicit RangeAddFenwick(const std::vector<T>& a)
        : RangeAddFenwick(fenwick_detail::checked_size(a.size())) {
        U prev{};
        for (unsigned i = 0; i < a.size(); ++i) {
            U d = U(a[i]) - prev;
            prev = U(a[i]);
            tree[i].add({d, U(d * U(i))});
            unsigned j = i | (i + 1);
            if (j < a.size()) tree[j].add(tree[i]);
        }
    }
    int size() const { return n; }
    bool empty() const { return n == 0; }
    void add(int l, int r, T x) {
        assert(0 <= l && l <= r && r <= n);
        if (l == r) return;
        change(l, U(x));
        if (r < n) change(r, U{} - U(x));
    }
    void add(int i, T x) { assert(0 <= i && i < n); add(i, i + 1, x); }
    void add_periodic(long long l, long long r, T x) {
        range1d_detail::periodic(n, l, r, [&](int a, int b, unsigned long long count) {
            U delta = U(x) * U(count);
            change(a, delta);
            if (b < n) change(b, U{} - delta);
        });
    }
    T sum_periodic(long long l, long long r) const {
        U ans{};
        range1d_detail::periodic(n, l, r, [&](int a, int b, unsigned long long count) {
            ans += U(sum(a, b)) * U(count);
        });
        return T(ans);
    }
    T get(int i) const {
        assert(0 <= i && i < n);
        return T(prefix(i + 1).diff);
    }
    void set(int i, T x) { add(i, T(U(x) - U(get(i)))); }
    T sum(int r) const {
        assert(0 <= r && r <= n);
        auto s = prefix(r);
        return T(s.diff * U(r) - s.weighted);
    }
    T sum(int l, int r) const {
        assert(0 <= l && l <= r && r <= n);
        return T(U(sum(r)) - U(sum(l)));
    }
    T all_sum() const { return sum(n); }
};

#endif // FenwickTree_HPP
