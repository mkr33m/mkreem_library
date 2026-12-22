#ifndef PersistentBinaryTrie_HPP
#define PersistentBinaryTrie_HPP

#include <array>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <stdexcept>
#include <type_traits>
#include <vector>

// 非負整数の完全永続多重集合。版 0 は空。更新は任意の版から分岐できる。
template <class T = unsigned, int Bits = std::numeric_limits<T>::digits>
class PersistentBinaryTrie {
    static_assert(std::is_integral_v<T> && !std::is_same_v<T, bool> && sizeof(T) <= 8);
    static_assert(1 <= Bits && Bits <= std::numeric_limits<T>::digits);
    using U = std::make_unsigned_t<T>;
    static constexpr U limit = std::numeric_limits<U>::max() >> (std::numeric_limits<U>::digits - Bits);
    static constexpr int max_int = std::numeric_limits<int>::max();

    // 複製した経路を連続配置し、更新側の子を p+1 で表す。
    // link の下位 1 bit に更新側の向き、上位 31 bit に反対側の子の番号を格納。
    // 子 0 の個数を持ち、子 1 は親の個数との差で求める。末端の葉は数だけで表す。
    struct Node {
        std::uint32_t link;
        int left;
    };
    struct Version {
        int root, count;
        U mask;
    };
    std::vector<Node> nodes_{{0, 0}};
    std::vector<Version> versions_{{0, 0, 0}};

    static int child(const Node* nodes, int p, unsigned d) {
        // 番号 0 は両方の子も 0 の空木。
        auto link = nodes[p].link;
        return (link & 1) == d ? p + (p != 0) : int(link >> 1);
    }
    static U checked(T x) {
        assert(U(x) <= limit);
        return U(x);
    }
    // 2^Bits や負数を含む検索境界は T に狭める前に比較する。
    template <class X>
    static int outside(X x) {
        static_assert(std::numeric_limits<X>::is_integer);
        if constexpr (std::numeric_limits<X>::is_signed) {
            if (x < 0) return -1;
        }
        if constexpr (std::numeric_limits<X>::digits > Bits) {
            if (x > X(limit)) return 1;
        }
        return 0;
    }
    Version at(int t) const {
        assert(0 <= t && t < version_count());
        return versions_[t];
    }
    int append(Version v) {
        if (version_count() == max_int)
            throw std::length_error("PersistentBinaryTrie: too many versions");
        versions_.push_back(v);
        return version();
    }
    int update(Version v, U x, int delta) {
        if (!delta) return append(v);
        if (nodes_.size() > std::size_t(max_int - Bits))
            throw std::length_error("PersistentBinaryTrie: too many nodes");
        int p = v.root;
        v.root = int(nodes_.size());
        v.count += delta;
        x ^= v.mask;
        for (int b = Bits - 1; b > 0; --b) {
            unsigned d = (x >> b) & 1;
            auto other = std::uint32_t(child(nodes_.data(), p, d ^ 1));
            int next = child(nodes_.data(), p, d);
            nodes_.push_back({(other << 1) | d, nodes_[p].left + (d == 0 ? delta : 0)});
            p = next;
        }
        nodes_.push_back({0, nodes_[p].left + ((x & 1) ? 0 : delta)});
        return append(v);
    }

public:
    // 版の追加後も有効。所有者の破棄・再構築後は使用できない。
    template <std::size_t N>
    class View {
        friend class PersistentBinaryTrie;
        using State = std::array<Version, N>;
        const PersistentBinaryTrie* owner_;
        State roots_;

        View(const PersistentBinaryTrie* owner, State roots) : owner_(owner), roots_(roots) {}

        // 各版の XOR タグが違っても、論理値の同じ接頭辞を同時にたどる。
        static State descend(const Node* nodes, State s, int b, unsigned d) {
            for (auto& v : s) {
                unsigned side = d ^ ((v.mask >> b) & 1);
                int left = nodes[v.root].left;
                v.count = side ? v.count - left : left;
                v.root = child(nodes, v.root, side);
            }
            return s;
        }

    public:
        using count_type = std::conditional_t<N == 4, long long, int>;

    private:
        static count_type weight(const State& s) {
            auto n = [&](int i) { return s[i].count; };
            if constexpr (N == 1) return n(0);
            if constexpr (N == 2) return n(0) - n(1);
            if constexpr (N == 4) return count_type(n(0)) + n(1) - n(2) - n(3);
        }
        template <class X>
        count_type rank(X x, T mask, bool inclusive) const {
            int side = outside(x);
            if (side) return side < 0 ? 0 : size();
            const Node* nodes = owner_->nodes_.data();
            State s = roots_;
            U key = U(x) ^ checked(mask);
            count_type ans = 0;
            for (int b = Bits - 1; b >= 0; --b) {
                unsigned d = (key >> b) & 1;
                auto before = weight(s);
                s = descend(nodes, s, b, d);
                if ((U(x) >> b) & 1) ans += before - weight(s);
            }
            return inclusive ? ans + weight(s) : ans;
        }
        std::optional<T> select(count_type k, T mask) const {
            if (k < 0 || k >= size()) return std::nullopt;
            return kth_smallest(k, mask);
        }

    public:
        count_type size() const { return weight(roots_); }
        bool empty() const { return size() == 0; }

        template <class X>
        count_type count(X x) const {
            if (outside(x)) return 0;
            const Node* nodes = owner_->nodes_.data();
            State s = roots_;
            for (int b = Bits - 1; b >= 0; --b)
                s = descend(nodes, s, b, (U(x) >> b) & 1);
            return weight(s);
        }
        template <class X>
        bool contains(X x) const { return count(x) != 0; }

        // mask を XOR した後の値を 0-indexed で返す。
        T kth_smallest(count_type k, T mask = 0) const {
            assert(0 <= k && k < size());
            const Node* nodes = owner_->nodes_.data();
            State s = roots_;
            U ans = 0, m = checked(mask);
            for (int b = Bits - 1; b >= 0; --b) {
                unsigned d = (m >> b) & 1;
                count_type cnt = weight(descend(nodes, s, b, d));
                unsigned right = k >= cnt;
                k -= right ? cnt : 0;
                ans |= U(right) << b;
                s = descend(nodes, s, b, d ^ right);
            }
            return T(ans);
        }
        T kth_largest(count_type k, T mask = 0) const {
            return kth_smallest(size() - 1 - k, mask);
        }
        T min(T mask = 0) const { return kth_smallest(0, mask); }
        T max(T mask = 0) const { return T(min(T(checked(mask) ^ limit)) ^ limit); }
        T min_xor(T x) const { return min(x); }
        T max_xor(T x) const { return max(x); }
        T argmin_xor(T x) const { return T(min(x) ^ x); }
        T argmax_xor(T x) const { return T(max(x) ^ x); }

        template <class X>
        count_type count_less(X x, T mask = 0) const { return rank(x, mask, false); }
        template <class X>
        count_type count_less_equal(X x, T mask = 0) const { return rank(x, mask, true); }
        template <class X>
        count_type count_greater(X x, T mask = 0) const { return size() - count_less_equal(x, mask); }
        template <class X>
        count_type count_greater_equal(X x, T mask = 0) const { return size() - count_less(x, mask); }
        template <class L, class R>
        count_type count_range(L l, R r, T mask = 0) const {
            auto n = count_less(r, mask) - count_less(l, mask);
            return n < 0 ? 0 : n;
        }
        template <class X>
        std::optional<T> lower_bound(X x, T mask = 0) const { return select(count_less(x, mask), mask); }
        template <class X>
        std::optional<T> upper_bound(X x, T mask = 0) const { return select(count_less_equal(x, mask), mask); }
        template <class X>
        std::optional<T> prev(X x, T mask = 0) const { return select(count_less(x, mask) - 1, mask); }
        template <class X>
        std::optional<T> floor(X x, T mask = 0) const { return select(count_less_equal(x, mask) - 1, mask); }
    };

    PersistentBinaryTrie() = default;
    explicit PersistentBinaryTrie(const std::vector<T>& a) { build(a); }

    void clear() {
        nodes_.resize(1);
        versions_.resize(1);
    }
    void reserve(std::size_t updates) {
        if (updates > std::size_t((max_int - 1) / Bits))
            throw std::length_error("PersistentBinaryTrie: too many updates");
        nodes_.reserve(1 + updates * Bits);
        versions_.reserve(1 + updates);
    }
    void build(const std::vector<T>& a) {
        clear();
        reserve(a.size());
        for (T x : a) insert(version(), x);
    }
    int version() const { return version_count() - 1; }
    int version_count() const { return int(versions_.size()); }
    int fork(int t) { return append(at(t)); }
    int xor_all(int t, T mask) {
        auto v = at(t);
        v.mask ^= checked(mask);
        return append(v);
    }
    int insert(int t, T x, int n = 1) {
        assert(n >= 0);
        auto v = at(t);
        if (n > max_int - v.count)
            throw std::overflow_error("PersistentBinaryTrie: too many elements");
        return update(v, checked(x), n);
    }
    // n 個に満たない場合は存在する分だけ消す。変化がなくても版を作る。
    int erase(int t, T x, int n = 1) {
        assert(n >= 0);
        int cnt = (*this)[t].count(x);
        return update(at(t), checked(x), -(cnt < n ? cnt : n));
    }
    int erase_all(int t, T x) { return erase(t, x, max_int); }

    View<1> operator[](int t) const { return {this, {at(t)}}; }
    // 差分ビューでは全ての値について合成後の多重度が非負であること。
    View<2> range(int l, int r) const { return {this, {at(r), at(l)}}; }
    View<4> path(int u, int v, int lca, int parent) const {
        return {this, {at(u), at(v), at(lca), at(parent)}};
    }
};

#endif // PersistentBinaryTrie_HPP
