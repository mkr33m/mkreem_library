#ifndef FenwickTree_HPP
#define FenwickTree_HPP

#include <cassert>
#include <cstddef>
#include <limits>
#include <type_traits>
#include <vector>

namespace fenwick_detail {
template<class T, bool = std::is_integral_v<T>>
struct Storage { using type = T; };
template<class T>
struct Storage<T, true> {
    // short 同士を掛ける際の int への暗黙の昇格も避ける。
    using type = std::conditional_t<(sizeof(T) < sizeof(unsigned)), unsigned, std::make_unsigned_t<T>>;
};
template<class T> using Value = std::conditional_t<std::is_same_v<T, __int128>,
    unsigned __int128, typename Storage<T>::type>;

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

    template<bool Strict>
    int bound(T x) const {
        unsigned pos = 0;
        U sum{};
        for (unsigned d = fenwick_detail::top_bit(n); d; d >>= 1) {
            unsigned next = pos + d;
            if (next > static_cast<unsigned>(n)) continue;
            U y = sum + tree[next - 1];
            if (Strict ? !(x < T(y)) : T(y) < x) {
                sum = y;
                pos = next;
            }
        }
        return static_cast<int>(pos);
    }

public:
    explicit FenwickTree(int n = 0) : n(n), tree((assert(n >= 0), n)) {}
    explicit FenwickTree(const std::vector<T>& a)
        : n(fenwick_detail::checked_size(a.size())), tree(a.begin(), a.end()) {
        for (unsigned i = 0; i < tree.size(); ++i) {
            unsigned j = i | (i + 1);
            if (j < tree.size()) tree[j] += tree[i];
        }
    }

    int size() const { return n; }
    bool empty() const { return n == 0; }
    void add(int i, T x) {
        assert(0 <= i && i < n);
        for (unsigned p = i; p < tree.size(); p |= p + 1) tree[p] += U(x);
    }
    T sum(int r) const {
        assert(0 <= r && r <= n);
        U s{};
        for (unsigned i = r; i; i &= i - 1) s += tree[i - 1];
        return T(s);
    }
    T sum(int l, int r) const {
        assert(0 <= l && l <= r && r <= n);
        U s{};
        // 両方の接頭辞に共通する祖先をたどらない。
        while (l != r) {
            if (l < r) {
                s += tree[r - 1];
                r &= r - 1;
            } else {
                s -= tree[l - 1];
                l &= l - 1;
            }
        }
        return T(s);
    }
    T get(int i) const {
        assert(0 <= i && i < n);
        U s = tree[i];
        unsigned left = unsigned(i) & (unsigned(i) + 1);
        for (unsigned p = i; p > left; p &= p - 1) s -= tree[p - 1];
        return T(s);
    }
    void set(int i, T x) { add(i, T(U(x) - U(get(i)))); }
    T all_sum() const { return sum(n); }

    // 非負列専用。sum(i + 1) >= x, > x となる最小の i。なければ n。
    int lower_bound(T x) const { return bound<false>(x); }
    int upper_bound(T x) const { return bound<true>(x); }
    std::vector<T> to_vector() const {
        auto a = tree;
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
