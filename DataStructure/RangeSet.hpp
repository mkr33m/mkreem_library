#ifndef RangeSet_HPP
#define RangeSet_HPP

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <initializer_list>
#include <iostream>
#include <iterator>
#include <limits>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>
#include "../Others/detail/default_io.hpp"

#include "../Others/macros.hpp"

namespace mkreem_rangeset_detail {

// 左端をキーとする AVL 木。部分木に登録された整数の個数と最長区間の幅を持つ。
template <class T, class W>
class IntervalTree {
    using Interval = std::pair<T, T>;

    struct Node {
        Interval value;
        Node* parent;
        Node* child[2] = {};
        int height = 1;
        W total, longest;

        W width() const { return W(value.second) - W(value.first); }
        Node(Interval v, Node* p) : value(v), parent(p), total(width()), longest(total) {}
        ~Node() {
            delete child[0];
            delete child[1];
        }
    };

    Node* root = nullptr;
    std::size_t count = 0;

    static int height(Node* p) { return p ? p->height : 0; }
    static W total(Node* p) { return p ? p->total : W(0); }
    static W longest(Node* p) { return p ? p->longest : W(0); }
    static void pull(Node* p) {
        Node *l = p->child[0], *r = p->child[1];
        p->height = 1 + std::max(height(l), height(r));
        p->total = total(l) + p->width() + total(r);
        p->longest = std::max(p->width(), std::max(longest(l), longest(r)));
    }

    static Node* extreme(Node* p, int d) {
        while (p && p->child[d]) p = p->child[d];
        return p;
    }
    static Node* step(Node* p, int d) {
        if (p->child[d]) return extreme(p->child[d], 1 - d);
        while (p->parent && p->parent->child[d] == p) p = p->parent;
        return p->parent;
    }

    void transplant(Node* p, Node* q) {
        if (p->parent) p->parent->child[p->parent->child[1] == p] = q;
        else root = q;
        if (q) q->parent = p->parent;
    }
    // d 側の子を部分木の根にする。
    Node* rotate(Node* p, int d) {
        Node* q = p->child[d];
        transplant(p, q);
        p->child[d] = q->child[1 - d];
        if (p->child[d]) p->child[d]->parent = p;
        q->child[1 - d] = p;
        p->parent = q;
        pull(p);
        pull(q);
        return q;
    }
    void rebalance(Node* p) {
        while (p) {
            pull(p);
            int diff = height(p->child[1]) - height(p->child[0]);
            if (diff > 1 || diff < -1) {
                int d = diff > 0;
                Node* q = p->child[d];
                if (height(q->child[d]) < height(q->child[1 - d])) rotate(q, 1 - d);
                p = rotate(p, d);
            }
            p = p->parent;
        }
    }

    static Node* build(const std::vector<Interval>& v, std::size_t l, std::size_t r, Node* parent) {
        if (l == r) return nullptr;
        std::size_t m = l + (r - l) / 2;
        auto p = std::make_unique<Node>(v[m], parent);
        p->child[0] = build(v, l, m, p.get());
        p->child[1] = build(v, m + 1, r, p.get());
        pull(p.get());
        return p.release();
    }
    static Node* clone(Node* src, Node* parent) {
        if (!src) return nullptr;
        auto p = std::make_unique<Node>(src->value, parent);
        p->child[0] = clone(src->child[0], p.get());
        p->child[1] = clone(src->child[1], p.get());
        pull(p.get());
        return p.release();
    }

public:
    class const_iterator {
        friend class IntervalTree;
        Node* node = nullptr;
        const IntervalTree* tree = nullptr;
        const_iterator(Node* p, const IntervalTree* t) : node(p), tree(t) {}

    public:
        using iterator_category = std::bidirectional_iterator_tag;
        using value_type = Interval;
        using difference_type = std::ptrdiff_t;
        using pointer = const Interval*;
        using reference = const Interval&;

        const_iterator() = default;
        reference operator*() const { return node->value; }
        pointer operator->() const { return &node->value; }
        bool operator==(const_iterator other) const { return node == other.node; }
        bool operator!=(const_iterator other) const { return node != other.node; }
        const_iterator& operator++() {
            node = step(node, 1);
            return *this;
        }
        const_iterator& operator--() {
            node = node ? step(node, 0) : extreme(tree->root, 1);
            return *this;
        }
        const_iterator operator++(int) { auto it = *this; ++*this; return it; }
        const_iterator operator--(int) { auto it = *this; --*this; return it; }
    };

    IntervalTree() = default;
    ~IntervalTree() { delete root; }
    IntervalTree(const IntervalTree& t) : root(clone(t.root, nullptr)), count(t.count) {}
    IntervalTree(IntervalTree&& t) noexcept
        : root(std::exchange(t.root, nullptr)), count(std::exchange(t.count, 0)) {}
    IntervalTree& operator=(IntervalTree t) noexcept {
        std::swap(root, t.root);
        std::swap(count, t.count);
        return *this;
    }

    std::size_t size() const { return count; }
    bool empty() const { return !root; }
    void clear() {
        delete root;
        root = nullptr;
        count = 0;
    }
    void assign_sorted(const std::vector<Interval>& v) {
        Node* p = build(v, 0, v.size(), nullptr);
        delete root;
        root = p;
        count = v.size();
    }
    const_iterator begin() const { return {extreme(root, 0), this}; }
    const_iterator end() const { return {nullptr, this}; }
    const_iterator upper_bound(T x) const {
        Node* ans = nullptr;
        for (Node* p = root; p; ) {
            if (p->value.first > x) {
                ans = p;
                p = p->child[0];
            } else {
                p = p->child[1];
            }
        }
        return {ans, this};
    }

    // pos の直前が挿入位置であることを前提とする。
    const_iterator emplace_hint(const_iterator pos, T l, T r) {
        Node* p = pos.node;
        int d = 0;
        if (!p || p->child[0]) {
            p = extreme(p ? p->child[0] : root, 1);
            d = 1;
        }
        Node* q = new Node({l, r}, p);
        if (p) p->child[d] = q;
        else root = q;
        ++count;
        rebalance(p);
        return {q, this};
    }
    const_iterator replace(const_iterator it, T l, T r) {
        it.node->value = {l, r};
        for (Node* p = it.node; p; p = p->parent) pull(p);
        return it;
    }
    const_iterator erase(const_iterator it) {
        Node* p = it.node;
        Node* next = step(p, 1);
        Node* start = p->parent;
        if (p->child[0] && p->child[1]) {
            // 後続ノード自体を移して、残る区間のイテレータを維持する。
            start = next->parent;
            if (start == p) {
                start = next;
            } else {
                transplant(next, next->child[1]);
                next->child[1] = p->child[1];
                next->child[1]->parent = next;
            }
            transplant(p, next);
            next->child[0] = p->child[0];
            next->child[0]->parent = next;
        } else {
            transplant(p, p->child[0] ? p->child[0] : p->child[1]);
        }
        p->child[0] = p->child[1] = nullptr;
        delete p;
        --count;
        rebalance(start);
        return {next, this};
    }

    W max_length() const { return longest(root); }
    W rank(T x) const {
        W ans = 0;
        for (Node* p = root; p; ) {
            auto [l, r] = p->value;
            if (x <= l) {
                p = p->child[0];
            } else {
                ans += total(p->child[0]);
                if (x < r) return ans + (W(x) - W(l));
                ans += p->width();
                p = p->child[1];
            }
        }
        return ans;
    }
    std::optional<T> kth(W k) const {
        if (k < 0 || k >= total(root)) return std::nullopt;
        for (Node* p = root; p; ) {
            W left = total(p->child[0]);
            if (k < left) {
                p = p->child[0];
            } else {
                k -= left;
                if (k < p->width()) {
                    T l = p->value.first;
                    // k が T の正の範囲を超えるときは、負の部分を引いてから変換する。
                    if (k > W(std::numeric_limits<T>::max())) return T(k - (W(0) - W(l)));
                    return T(l + T(k));
                }
                k -= p->width();
                p = p->child[1];
            }
        }
        return std::nullopt;
    }
    std::optional<T> kth_mex(W k) const {
        if (k < 0) return std::nullopt;
        W negative = rank(0), passed = 0;
        for (Node* p = root; p; ) {
            T l = p->value.first;
            W before = passed + total(p->child[0]);
            // l > 0 なら [0, l) に含まれる登録済みの整数は before - negative 個。
            if (l > 0 && k < W(l) - (before - negative)) {
                p = p->child[0];
            } else {
                passed = before + p->width();
                p = p->child[1];
            }
        }
        W used = passed - negative;
        if (k > W(std::numeric_limits<T>::max()) - used) return std::nullopt;
        return T(k + used);
    }
};

} // namespace mkreem_rangeset_detail

// 重複も隣接もしない非空の半開区間 [l, r) を左端順に保持する。
// 最大値は右端として使えるが、点としては登録できない。
template <class T, bool Indexed = false>
struct RangeSet {
    static_assert(std::is_integral_v<T> && std::is_signed_v<T> && sizeof(T) <= 8,
                  "RangeSet requires a signed integer of at most 64 bits");
    using width_type = std::conditional_t<(sizeof(T) < 8), long long, unsigned long long>;
    using interval_type = std::pair<T, T>;

private:
    using W = width_type;
    using Intervals = std::vector<interval_type>;
    using Tree = std::conditional_t<Indexed, mkreem_rangeset_detail::IntervalTree<T, W>,
                                    std::map<T, T>>;
    using Iter = typename Tree::const_iterator;
    using Cursor = decltype(std::declval<Tree&>().begin());
    static constexpr T limit = std::numeric_limits<T>::max();
    Tree tree;
    W total = 0;
    T missing = 0;

    static W width(T l, T r) {
        // 64 bit では符号なしの差を取る。最小値から最大値までの幅も表せる。
        return W(r) - W(l);
    }

    template <class K>
    static bool valid_index(K k) {
        static_assert(std::is_integral_v<K> && sizeof(K) <= 8);
        if constexpr (std::is_signed_v<K>) {
            if (k < 0) return false;
        }
        return static_cast<unsigned long long>(k) <= std::numeric_limits<W>::max();
    }

    static void check_point(T x) {
        if (x == limit) throw std::out_of_range("RangeSet: no representable right endpoint");
    }

    // it の前後関係は変わらない。左端を変える場合もノードを再利用する。
    void replace(Cursor it, T l, T r) {
        if constexpr (Indexed) {
            tree.replace(it, l, r);
        } else if (it->first == l) {
            it->second = r;
        } else {
            auto pos = std::next(it);
            auto node = tree.extract(it);
            node.key() = l;
            node.mapped() = r;
            tree.insert(pos, std::move(node));
        }
    }

    // pos は upper_bound(l)。挿入後の次の区間を返し、昇順挿入で再探索を避ける。
    Cursor add(Cursor pos, T l, T r) {
        auto keep = pos;
        W old = 0;
        if (pos != begin()) {
            auto p = std::prev(pos);
            if (p->second >= r) return pos;
            if (p->second >= l) {
                keep = p;
                l = p->first;
                old = width(l, p->second);
            }
        }
        if (old == 0 && pos != end() && pos->first <= r) {
            keep = pos++;
            old = width(keep->first, keep->second);
            r = std::max(r, keep->second);
        }
        while (pos != end() && pos->first <= r) {
            old += width(pos->first, pos->second);
            r = std::max(r, pos->second);
            pos = tree.erase(pos);
        }
        if (old) replace(keep, l, r);
        else tree.emplace_hint(pos, l, r);
        total += width(l, r) - old;
        if (l <= missing && missing < r) missing = r;
        return pos;
    }

    void removed(T l, T r, W n) {
        total -= n;
        // [0, missing) はすべて登録済み。
        if (l < missing && r > 0) missing = std::max<T>(l, 0);
    }

    // 単点の更新は左右 1 区間ずつだけを見る。戻り値は更新前の所属。
    enum class Action { Insert, Erase, Toggle };
    template <Action action>
    bool edit_point(T x) {
        if constexpr (action == Action::Erase) {
            if (x == limit) return false;
        } else {
            check_point(x);
        }
        T y = T(x + 1);
        auto pos = tree.upper_bound(x);
        auto p = pos == begin() ? tree.end() : std::prev(pos);
        if (p != end() && p->second > x) {
            if constexpr (action != Action::Insert) {
                T l = p->first, r = p->second;
                if (l == x) {
                    if (r == y) tree.erase(p);
                    else replace(p, y, r);
                } else {
                    replace(p, l, x);
                    if (y < r) tree.emplace_hint(pos, y, r);
                }
                removed(x, y, 1);
            }
            return true;
        }
        if constexpr (action != Action::Erase) {
            bool left = p != end() && p->second == x;
            bool right = pos != end() && pos->first == y;
            T r = right ? pos->second : y;
            if (left) {
                if (right) tree.erase(pos);
                replace(p, p->first, r);
            } else if (right) {
                replace(pos, x, r);
            } else {
                tree.emplace_hint(pos, x, y);
            }
            ++total;
            if (missing == x) missing = r;
        }
        return false;
    }

    // x を含む区間、なければ x より右の最初の区間。
    template <class S>
    static auto first_at(S& t, T x) {
        auto pos = t.upper_bound(x);
        if (pos != t.begin()) {
            auto p = std::prev(pos);
            if (p->second > x) return p;
        }
        return pos;
    }

    void assign(const Intervals& a) {
        if constexpr (Indexed) {
            tree.assign_sorted(a);
        } else {
            tree.clear();
            for (auto [l, r] : a) tree.emplace_hint(tree.end(), l, r);
        }
        total = 0;
        missing = 0;
        for (auto [l, r] : a) {
            total += width(l, r);
            if (l <= 0 && r > 0) missing = r;
        }
    }

    static void append(Intervals& a, T l, T r) {
        if (l == r) return;
        if (!a.empty() && a.back().second >= l) {
            a.back().second = std::max(a.back().second, r);
        } else {
            a.emplace_back(l, r);
        }
    }

    // 双方の端点を順に処理。同じ座標での出入りはまとめて反映する。
    template <class Predicate>
    RangeSet combine(const RangeSet& b, Predicate take) const {
        Intervals a;
        auto i = begin(), j = b.begin();
        bool left = false, right = false;
        T start = 0;
        while (i != end() || j != b.end()) {
            T x = i == end() ? limit : (left ? i->second : i->first);
            T y = j == b.end() ? limit : (right ? j->second : j->first);
            T at = std::min(x, y);
            bool before = take(left, right);
            if (x == at && i != end()) {
                if (left) ++i;
                left = !left;
            }
            if (y == at && j != b.end()) {
                if (right) ++j;
                right = !right;
            }
            bool after = take(left, right);
            if (!before && after) start = at;
            if (before && !after) a.emplace_back(start, at);
        }
        RangeSet result;
        result.assign(a);
        return result;
    }

public:
    using const_iterator = Iter;
    RangeSet() = default;
    RangeSet(std::initializer_list<T> a) { build(std::vector<T>(a)); }
    explicit RangeSet(std::vector<T> a) { build(std::move(a)); }
    RangeSet(const RangeSet&) = default;
    RangeSet& operator=(const RangeSet&) = default;
    RangeSet(RangeSet&& b) noexcept
        : tree(std::move(b.tree)), total(b.total), missing(b.missing) {
        b.clear();
    }
    RangeSet& operator=(RangeSet&& b) noexcept {
        if (this != &b) {
            tree = std::move(b.tree);
            total = b.total;
            missing = b.missing;
            b.clear();
        }
        return *this;
    }

    void clear() {
        tree.clear();
        total = 0;
        missing = 0;
    }
    bool empty() const { return tree.empty(); }
    int size() const { return static_cast<int>(tree.size()); }
    std::size_t interval_count() const { return tree.size(); }
    W sum_all() const { return total; }
    W total_length() const { return total; }
    Iter begin() const { return tree.begin(); }
    Iter end() const { return tree.end(); }

    void build(std::vector<T> a) {
        std::sort(a.begin(), a.end());
        build_sorted(a);
    }
    void build_sorted(const std::vector<T>& a) {
        assert(std::is_sorted(a.begin(), a.end()));
        if (!a.empty()) check_point(a.back());
        Intervals v;
        for (T x : a) append(v, x, T(x + 1));
        assign(v);
    }
    void build_intervals(Intervals a) {
        std::sort(a.begin(), a.end());
        Intervals v;
        for (auto [l, r] : a) {
            assert(l <= r);
            append(v, l, r);
        }
        assign(v);
    }

    W insert(T x) { return !edit_point<Action::Insert>(x); }
    W erase(T x) { return edit_point<Action::Erase>(x); }
    bool toggle(T x) { return !edit_point<Action::Toggle>(x); }

    W insert(T l, T r) {
        assert(l <= r);
        if (l == r) return 0;
        W before = total;
        add(tree.upper_bound(l), l, r);
        return total - before;
    }

    W erase(T l, T r) {
        assert(l <= r);
        if (l == r) return 0;
        W n = 0;
        auto pos = first_at(tree, l);
        while (pos != end() && pos->first < r) {
            T a = pos->first, b = pos->second;
            n += width(std::max(a, l), std::min(b, r));
            if (a < l) {
                replace(pos, a, l);
                ++pos;
                if (r < b) {
                    tree.emplace_hint(pos, r, b);
                    break;
                }
            } else if (r < b) {
                replace(pos, r, b);
                break;
            } else {
                pos = tree.erase(pos);
            }
        }
        removed(l, r, n);
        return n;
    }

    void flip(T l, T r) {
        assert(l <= r);
        if (l == r) return;
        auto v = gaps(l, r);
        erase(l, r);
        auto pos = tree.upper_bound(l);
        for (auto [a, b] : v) pos = add(pos, a, b);
    }

    std::optional<interval_type> find_interval(T x) const {
        auto pos = tree.upper_bound(x);
        if (pos == begin() || (--pos)->second <= x) return std::nullopt;
        return interval_type(*pos);
    }
    std::optional<interval_type> find_interval(T l, T r) const {
        assert(l <= r);
        if (l == r) return std::nullopt;
        auto p = find_interval(l);
        if (p && p->second >= r) return p;
        return std::nullopt;
    }
    bool contains(T x) const { return find_interval(x).has_value(); }
    bool contains(T l, T r) const { return l == r || find_interval(l, r).has_value(); }
    bool contained(T x) const { return contains(x); }
    bool covered(T l, T r) const { return contains(l, r); }

    // 既存コード用。未発見の場合は従来と同じ値を返す。
    interval_type covered_by(T x) const {
        return find_interval(x).value_or(interval_type{-limit / 2, -limit / 2});
    }
    interval_type covered_by(T l, T r) const {
        return find_interval(l, r).value_or(interval_type{-limit / 2, -limit / 2});
    }
    bool intersects(T l, T r) const {
        assert(l <= r);
        if (l == r) return false;
        auto pos = first_at(tree, l);
        return pos != end() && pos->first < r;
    }
    T mex(T x = 0) const {
        if (x == 0) return missing;
        auto p = find_interval(x);
        return p ? p->second : x;
    }
    std::optional<T> prev_mex(T x) const {
        auto p = find_interval(x);
        if (!p) return x;
        if (p->first == std::numeric_limits<T>::lowest()) return std::nullopt;
        return T(p->first - 1);
    }
    std::optional<T> min() const {
        if (empty()) return std::nullopt;
        return begin()->first;
    }
    std::optional<T> max() const {
        if (empty()) return std::nullopt;
        return T(std::prev(end())->second - 1);
    }
    std::optional<T> next_ge(T x) const {
        auto pos = first_at(tree, x);
        if (pos == end()) return std::nullopt;
        return std::max(x, pos->first);
    }
    std::optional<T> next_gt(T x) const {
        if (x == limit) return std::nullopt;
        return next_ge(T(x + 1));
    }
    std::optional<T> prev_le(T x) const {
        auto pos = tree.upper_bound(x);
        if (pos == begin()) return std::nullopt;
        return std::min(x, T((--pos)->second - 1));
    }
    std::optional<T> prev_lt(T x) const {
        if (x == std::numeric_limits<T>::lowest()) return std::nullopt;
        return prev_le(T(x - 1));
    }

    W count(T l, T r) const {
        assert(l <= r);
        if (l == r) return 0;
        if constexpr (Indexed) return tree.rank(r) - tree.rank(l);
        W n = 0;
        for (auto p = first_at(tree, l); p != end() && p->first < r; ++p) {
            n += width(std::max(p->first, l), std::min(p->second, r));
        }
        return n;
    }
    W rank(T x) const {
        if constexpr (Indexed) return tree.rank(x);
        return count(std::numeric_limits<T>::lowest(), x);
    }
    template <class K>
    std::optional<T> kth(K index) const {
        if (!valid_index(index)) return std::nullopt;
        W k = W(index);
        if constexpr (Indexed) return tree.kth(k);
        if (k >= total) return std::nullopt;
        for (auto [l, r] : *this) {
            W n = width(l, r);
            if (k < n) {
                if (k > W(limit)) return T(k - width(l, 0));
                return T(l + T(k));
            }
            k -= n;
        }
        return std::nullopt;
    }
    // 0 以上の未登録値のうち、0-indexed で k 番目。
    template <class K>
    std::optional<T> kth_mex(K index) const {
        if (!valid_index(index)) return std::nullopt;
        W k = W(index);
        if constexpr (Indexed) return tree.kth_mex(k);
        T x = 0;
        for (auto [l, r] : *this) {
            if (r <= 0) continue;
            if (x < l) {
                W n = width(x, l);
                if (k < n) return T(x + T(k));
                k -= n;
            }
            x = r;
        }
        if (k > width(x, limit)) return std::nullopt;
        return T(x + T(k));
    }
    W max_length() const {
        if constexpr (Indexed) return tree.max_length();
        W best = 0;
        for (auto [l, r] : *this) best = std::max(best, width(l, r));
        return best;
    }

    Intervals intersection(T l, T r) const {
        assert(l <= r);
        Intervals v;
        if (l == r) return v;
        for (auto p = first_at(tree, l); p != end() && p->first < r; ++p) {
            v.emplace_back(std::max(l, p->first), std::min(r, p->second));
        }
        return v;
    }
    Intervals gaps(T l, T r) const {
        assert(l <= r);
        Intervals v;
        for (auto p = first_at(tree, l); p != end() && p->first < r; ++p) {
            if (l < p->first) v.emplace_back(l, p->first);
            l = p->second;
        }
        if (l < r) v.emplace_back(l, r);
        return v;
    }
    RangeSet complement(T l, T r) const {
        RangeSet result;
        result.assign(gaps(l, r));
        return result;
    }
    RangeSet operator|(const RangeSet& b) const {
        return combine(b, [](bool x, bool y) { return x || y; });
    }
    RangeSet operator&(const RangeSet& b) const {
        return combine(b, [](bool x, bool y) { return x && y; });
    }
    RangeSet operator-(const RangeSet& b) const {
        return combine(b, [](bool x, bool y) { return x && !y; });
    }
    RangeSet operator^(const RangeSet& b) const {
        return combine(b, [](bool x, bool y) { return x != y; });
    }
    RangeSet& operator|=(const RangeSet& b) { return *this = *this | b; }
    RangeSet& operator&=(const RangeSet& b) { return *this = *this & b; }
    RangeSet& operator-=(const RangeSet& b) { return *this = *this - b; }
    RangeSet& operator^=(const RangeSet& b) { return *this = *this ^ b; }

    Intervals to_vector() const {
        Intervals v;
        v.reserve(interval_count());
        for (const auto& p : *this) v.emplace_back(p);
        return v;
    }
    std::set<interval_type> get_intervals() const {
        std::set<interval_type> result;
        for (auto [l, r] : *this) result.emplace_hint(result.end(), l, r);
        return result;
    }
    void output() const {
        auto put = [](const auto& x) {
            if (!contest_io_detail::write_fast(std::cout, x)) std::cout << x;
        };
        for (auto [l, r] : *this) {
            put('[');
            put(+l);
            put(", ");
            put(+r);
            put(")\n");
        }
    }
};

template <class T>
using RangeSetOrderStatistic = RangeSet<T, true>;

#endif // RangeSet_HPP
