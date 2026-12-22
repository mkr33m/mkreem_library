#ifndef BinaryTrie_HPP
#define BinaryTrie_HPP

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

namespace binary_trie_detail {
template<class U, bool Enable>
struct PairInfo {};
template<class U>
struct PairInfo<U, true> { U best; };
} // namespace binary_trie_detail

// 非負整数の多重集合。単子の経路を圧縮し、異なる値ごとに葉を 1 個だけ持つ。
// mask 付きの検索は各値を一時的に XOR した集合に対する操作（返り値も XOR 後）。
template<class T = unsigned, int Bits = std::numeric_limits<T>::digits, bool TrackMinPair = false>
class BinaryTrie {
    static_assert(std::is_integral_v<T> && !std::is_same_v<T, bool> && sizeof(T) <= 8);
    static_assert(1 <= Bits && Bits <= std::numeric_limits<T>::digits);
    using U = std::make_unsigned_t<T>;
    static constexpr U limit = U(UINT64_MAX >> (64 - Bits));
    static constexpr int none = std::numeric_limits<int>::max();

    // 非負の添字は分岐、負の添字は葉の添字のビット反転。
    // pivot は共通接頭辞の直後を 1、残りを 0 とした値。最下位の 1 が分岐位置。
    struct Branch : binary_trie_detail::PairInfo<U, TrackMinPair> {
        U pivot;
        int child[2], weight[2], distinct;
        U flag() const { return U(pivot & -pivot); }
        int side(U x) const { return (x & flag()) != 0; }
        bool covers(U x) const { return (x ^ pivot) <= (pivot ^ (pivot - 1)); }
    };
    struct Leaf { U key; int count; };
    std::vector<Branch> branches;
    std::vector<Leaf> leaves;
    int root = none, free_branch = none, free_leaf = none, total = 0;
    U lazy = 0;

    int weight(int p) const {
        return p < 0 ? leaves[~p].count : branches[p].weight[0] + branches[p].weight[1];
    }
    int distinct(int p) const { return p < 0 ? 1 : branches[p].distinct; }
    U best_pair(int p) const {
        if (p < 0) return leaves[~p].count > 1 ? 0 : limit;
        const Branch& b = branches[p];
        if constexpr (TrackMinPair) return b.best;
        else {
            int l = b.child[0], r = b.child[1];
            if (l < 0 && r < 0) return leaves[~l].key ^ leaves[~r].key;
            return std::min(best_pair(l), best_pair(r));
        }
    }
    void pull_pair(Branch& b) {
        if constexpr (TrackMinPair) {
            int l = b.child[0], r = b.child[1];
            // 跨ぐ組は分岐ビットが 1。子の中に組があればそちらが必ず小さい。
            b.best = b.weight[0] == 1 && b.weight[1] == 1
                ? U(leaves[~l].key ^ leaves[~r].key) : std::min(best_pair(l), best_pair(r));
        }
    }
    int make_leaf(U x, int c) {
        int id = free_leaf;
        if (id == none) {
            id = int(leaves.size());
            leaves.push_back({x, c});
        } else {
            free_leaf = leaves[id].count;
            leaves[id] = {x, c};
        }
        return ~id;
    }
    int join(U pivot, int l, int r) {
        int p = free_branch;
        if (p == none) {
            p = int(branches.size());
            branches.emplace_back();
        } else {
            free_branch = branches[p].child[0];
        }
        Branch& b = branches[p];
        b.pivot = pivot;
        b.child[0] = l;
        b.child[1] = r;
        b.weight[0] = weight(l);
        b.weight[1] = weight(r);
        b.distinct = distinct(l) + distinct(r);
        pull_pair(b);
        return p;
    }
    // 異なるキー（または共通接頭辞が異なる部分木）の最上位の相違点で分割。
    static U split(U x, U y) {
        assert(x != y);
        U f = U(1ULL << (63 - __builtin_clzll(x ^ y)));
        return U((x | f) & ~(f - 1));
    }

    // 親の番号と降りた方向を 1 語にまとめる。配列が再確保されても有効。
    struct Path {
        unsigned edges[Bits];
        int depth = 0;
        void push(int p, int d) { edges[depth++] = 2u * unsigned(p) + d; }
    };
    void replace(const Path& path, int p) {
        if (!path.depth) root = p;
        else {
            unsigned e = path.edges[path.depth - 1];
            branches[e >> 1].child[e & 1] = p;
        }
    }
    void update(Path& path, int delta, int kinds) {
        total += delta;
        while (path.depth) {
            unsigned e = path.edges[--path.depth];
            Branch& b = branches[e >> 1];
            b.weight[e & 1] += delta;
            b.distinct += kinds;
            pull_pair(b);
        }
    }
    int add(U x, int c, bool unique) {
        assert(x <= limit && c > 0);
        x ^= lazy;
        Path path;
        int p = root;
        if (p != none) {
            while (p >= 0 && branches[p].covers(x)) {
                const Branch& b = branches[p];
                int d = b.side(x);
                path.push(p, d);
                p = b.child[d];
            }
            if (unique && p < 0 && leaves[~p].key == x) return 0;
        }
        if (c > none - total) throw std::length_error("BinaryTrie: too many elements");
        if (p < 0 && leaves[~p].key == x) {
            leaves[~p].count += c;
            update(path, c, 0);
            return leaves[~p].count;
        }
        int q = make_leaf(x, c);
        if (p != none) {
            U pivot = split(x, p < 0 ? leaves[~p].key : branches[p].pivot);
            q = x < pivot ? join(pivot, q, p) : join(pivot, p, q);
        }
        replace(path, q);
        update(path, c, 1);
        return c;
    }
    int remove_leaf(Path& path, int p, int c) {
        Leaf& leaf = leaves[~p];
        if (leaf.count > c) {
            leaf.count -= c;
            update(path, -c, 0);
        } else {
            c = leaf.count;
            leaf.count = free_leaf;
            free_leaf = ~p;
            if (!path.depth) root = none;
            else {
                unsigned e = path.edges[--path.depth];
                Branch& b = branches[e >> 1];
                replace(path, b.child[1 - (e & 1)]);
                b.child[0] = free_branch;
                free_branch = int(e >> 1);
            }
            update(path, -c, -1);
        }
        return c;
    }

    U transform(T mask) const {
        assert(U(mask) <= limit);
        return lazy ^ U(mask);
    }
    U extreme(int p, U m) const {
        while (p >= 0) {
            const Branch& b = branches[p];
            p = b.child[b.side(m)];
        }
        return leaves[~p].key ^ m;
    }
    template<bool Distinct, bool Record = false>
    int select_leaf(int k, U m, Path* path = nullptr) const {
        assert(0 <= k && k < (Distinct ? distinct_size() : size()));
        int p = root;
        if constexpr (!Distinct && !Record) {
            if (m == 0) {
                while (p >= 0) {
                    const Branch& b = branches[p];
                    int d = k >= b.weight[0];
                    k -= b.weight[0] & -d;
                    p = b.child[d];
                }
                return p;
            }
        }
        while (p >= 0) {
            const Branch& b = branches[p];
            int d = b.side(m);
            int n = Distinct ? distinct(b.child[d]) : b.weight[d];
            int right = k >= n;
            k -= n & -right;
            d ^= right;
            if constexpr (Record) path->push(p, d);
            p = b.child[d];
        }
        return p;
    }

    // 閾値は T への変換前に判定する。2^Bits や負の端点も扱える。
    template<class I>
    static int outside(I x) {
        static_assert(std::numeric_limits<I>::is_integer);
        if constexpr (std::numeric_limits<I>::is_signed) if (x < 0) return -1;
        if constexpr (std::numeric_limits<I>::digits > Bits) if (x > I(limit)) return 1;
        return 0;
    }
    template<bool Inclusive, bool Distinct = false, class I>
    int rank_of(I x, U m) const {
        if (empty()) return 0;
        int out = outside(x);
        if (out) return out < 0 ? 0 : (Distinct ? distinct_size() : size());
        U target = U(x) ^ m;
        int p = root, ans = 0;
        if constexpr (!Distinct) {
            // XOR がなければ pivot との大小だけで決まる。範囲外でも端の葉まで進む。
            if (m == 0) {
                while (p >= 0) {
                    const Branch& b = branches[p];
                    int d = U(x) >= b.pivot;
                    ans += b.weight[0] & -d;
                    p = b.child[d];
                }
                U y = leaves[~p].key;
                return ans + ((Inclusive ? y <= U(x) : y < U(x)) ? leaves[~p].count : 0);
            }
        }
        while (p >= 0) {
            const Branch& b = branches[p];
            if (!b.covers(target)) {
                if ((b.pivot ^ m) < U(x)) ans += Distinct ? b.distinct : weight(p);
                return ans;
            }
            int d = b.side(target);
            if constexpr (Distinct) {
                if (b.side(U(x))) ans += distinct(b.child[d ^ 1]);
            } else {
                ans += b.weight[b.side(m)] & -b.side(U(x));
            }
            p = b.child[d];
        }
        U y = leaves[~p].key ^ m;
        if (Inclusive ? y <= U(x) : y < U(x)) ans += Distinct ? 1 : leaves[~p].count;
        return ans;
    }
    // 降順は全ビットを反転して昇順に帰着。候補の兄弟を 1 個だけ記憶する。
    template<bool Reverse, bool Strict, class I>
    std::optional<T> bound(I x, U m) const {
        if (empty()) return std::nullopt;
        constexpr U rev = Reverse ? limit : 0;
        m ^= rev;
        int out = outside(x);
        if (out) {
            if ((out < 0) == Reverse) return std::nullopt;
            return T(extreme(root, m) ^ rev);
        }
        U q = U(x) ^ rev;
        if constexpr (Strict) {
            if (q == limit) return std::nullopt;
            ++q;
        }
        U target = q ^ m;
        int p = root, next = none;
        while (p >= 0) {
            const Branch& b = branches[p];
            if (!b.covers(target)) {
                if ((b.pivot ^ m) > q) next = p;
                break;
            }
            int d = b.side(target);
            if (!b.side(q)) next = b.child[d ^ 1];
            p = b.child[d];
        }
        if (p < 0 && (leaves[~p].key ^ m) >= q) next = p;
        if (next == none) return std::nullopt;
        return T(extreme(next, m) ^ rev);
    }
    template<class F>
    void visit(int p, U m, F& f) const {
        while (p >= 0) {
            const Branch& b = branches[p];
            int d = b.side(m);
            visit(b.child[d], m, f);
            p = b.child[1 - d];
        }
        f(T(leaves[~p].key ^ m), leaves[~p].count);
    }

    // 左右を結ぶ辺の最小値。反転した距離で最小化すれば最大値も得られる。
    U cross(int p, U reverse) const {
        const Branch& b = branches[p];
        int l = b.child[0], r = b.child[1];
        if (distinct(l) > distinct(r)) std::swap(l, r);
        U ans = limit;
        auto probe = [&](T x, int) { ans = std::min(ans, extreme(r, U(x) ^ reverse)); };
        visit(l, 0, probe);
        return ans ^ reverse;
    }
    using Cost = std::conditional_t<(Bits <= 32), std::uint64_t, __uint128_t>;
    Cost mst(int p) const {
        if (p < 0) return 0;
        const Branch& b = branches[p];
        return mst(b.child[0]) + mst(b.child[1]) + cross(p, 0);
    }

public:
    BinaryTrie() = default;
    explicit BinaryTrie(std::vector<T> a) { build(std::move(a)); }
    int size() const { return total; }
    bool empty() const { return root == none; }
    int distinct_size() const { return empty() ? 0 : distinct(root); }

    void reserve(std::size_t n) {
        if (n > std::size_t(none)) throw std::length_error("BinaryTrie: too many keys");
        leaves.reserve(n);
        if (n) branches.reserve(n - 1);
    }
    std::size_t memory_bytes() const {
        return leaves.capacity() * sizeof(Leaf) + branches.capacity() * sizeof(Branch);
    }
    void clear() {
        branches.clear();
        leaves.clear();
        root = free_branch = free_leaf = none;
        total = lazy = 0;
    }
    void build(std::vector<T> a) {
        std::sort(a.begin(), a.end());
        build_sorted(a);
    }
    // 昇順に葉を追加し、右端の経路で分岐位置が確定したものからまとめる。
    void build_sorted(const std::vector<T>& a) {
        if (a.size() > std::size_t(none)) throw std::length_error("BinaryTrie: too many elements");
        clear();
        if (a.empty()) return;
        int n = int(a.size());
        if (a.size() > leaves.capacity()) {
            int d = 1;
            for (int i = 1; i < n; ++i) d += a[i - 1] != a[i];
            reserve(d);
        }
        struct Pending { U pivot; int left; };
        Pending stack[Bits];
        int top = 0;
        auto close = [&]() {
            auto t = stack[--top];
            root = join(t.pivot, t.left, root);
        };
        for (int i = 0; i < n;) {
            U x = U(a[i]);
            assert(x <= limit && (!i || a[i - 1] < a[i]));
            if (i) {
                U pivot = split(U(a[i - 1]), x);
                U f = U(pivot & -pivot);
                while (top && (stack[top - 1].pivot & -stack[top - 1].pivot) < f) close();
                stack[top++] = {pivot, root};
            }
            int j = i + 1;
            while (j < n && a[i] == a[j]) ++j;
            root = make_leaf(x, j - i);
            i = j;
        }
        while (top) close();
        total = n;
    }
    int insert(T x, int c = 1) { return add(U(x), c, false); }
    bool insert_unique(T x) { return add(U(x), 1, true) != 0; }
    int erase(T x, int c = 1) {
        assert(c > 0);
        if (empty() || U(x) > limit) return 0;
        U y = U(x) ^ lazy;
        Path path;
        int p = root;
        while (p >= 0) {
            const Branch& b = branches[p];
            int d = b.side(y);
            path.push(p, d);
            p = b.child[d];
        }
        return leaves[~p].key == y ? remove_leaf(path, p, c) : 0;
    }
    int erase_all(T x) { return erase(x, none); }
    void xor_all(T x) { lazy = transform(x); }

    template<class I>
    int count(I x) const {
        if (empty() || outside(x)) return 0;
        U y = U(x) ^ lazy;
        int p = root;
        while (p >= 0) {
            const Branch& b = branches[p];
            p = b.child[b.side(y)];
        }
        return leaves[~p].key == y ? leaves[~p].count : 0;
    }
    template<class I>
    bool contains(I x) const { return count(x) != 0; }
    T min(T mask = 0) const {
        assert(!empty());
        return T(extreme(root, transform(mask)));
    }
    T max(T mask = 0) const {
        assert(!empty());
        return T(extreme(root, transform(mask) ^ limit) ^ limit);
    }
    T min_xor(T x) const { return min(x); }
    T max_xor(T x) const { return max(x); }
    T argmin_xor(T x) const { return T(min(x) ^ x); }
    T argmax_xor(T x) const { return T(max(x) ^ x); }
    T min_pair_xor() const {
        assert(total >= 2);
        if (total != distinct_size()) return 0;
        return T(best_pair(root));
    }
    T max_pair_xor() const {
        assert(total >= 2);
        return root < 0 ? 0 : T(cross(root, limit));
    }
    // 添字の異なる組 i < j を数える。一括 XOR は距離を変えない。
    template<class I>
    long long count_pairs_less(I x) const {
        if (total < 2 || x <= 0) return 0;
        if (outside(x)) return 1LL * total * (total - 1) / 2;
        long long ans = 0;
        auto add_pairs = [&](T key, int c) {
            ans += 1LL * c * (rank_of<false>(x, U(key)) - 1);
        };
        visit(root, 0, add_pairs);
        return ans / 2;
    }
    template<class L, class R>
    long long count_pairs_range(L l, R r) const {
        return std::max(0LL, count_pairs_less(r) - count_pairs_less(l));
    }
    // 頂点は各要素、辺重みは XOR。重複は重み 0 で結べる。
    Cost xor_mst_cost() const { return empty() ? 0 : mst(root); }

    T kth_smallest(int k, T mask = 0) const {
        U m = transform(mask);
        return T(leaves[~select_leaf<false>(k, m)].key ^ m);
    }
    T kth_largest(int k, T mask = 0) const {
        assert(0 <= k && k < total);
        return kth_smallest(total - 1 - k, mask);
    }
    T kth_distinct(int k, T mask = 0) const {
        U m = transform(mask);
        return T(leaves[~select_leaf<true>(k, m)].key ^ m);
    }
    T pop_kth(int k, T mask = 0) {
        U m = transform(mask);
        Path path;
        int p = select_leaf<false, true>(k, m, &path);
        T x = T(leaves[~p].key ^ m);
        remove_leaf(path, p, 1);
        return x;
    }
    T pop_min(T mask = 0) { return pop_kth(0, mask); }
    T pop_max(T mask = 0) { return pop_kth(total - 1, mask); }

    template<class I>
    int count_less(I x, T mask = 0) const { return rank_of<false>(x, transform(mask)); }
    template<class I>
    int count_less_equal(I x, T mask = 0) const { return rank_of<true>(x, transform(mask)); }
    template<class I>
    int count_greater(I x, T mask = 0) const { return total - count_less_equal(x, mask); }
    template<class I>
    int count_greater_equal(I x, T mask = 0) const { return total - count_less(x, mask); }
    template<class L, class R>
    int count_range(L l, R r, T mask = 0) const {
        return std::max(0, count_less(r, mask) - count_less(l, mask));
    }
    template<class I>
    int distinct_less(I x, T mask = 0) const { return rank_of<false, true>(x, transform(mask)); }
    template<class I>
    std::optional<T> lower_bound(I x, T mask = 0) const { return bound<false, false>(x, transform(mask)); }
    template<class I>
    std::optional<T> upper_bound(I x, T mask = 0) const { return bound<false, true>(x, transform(mask)); }
    template<class I>
    std::optional<T> prev(I x, T mask = 0) const { return bound<true, true>(x, transform(mask)); }
    template<class I>
    std::optional<T> floor(I x, T mask = 0) const { return bound<true, false>(x, transform(mask)); }

    // k は手前で飛ばした登録値の異なる個数を加えた順位。
    // 分岐点 mid より小さい側が持つ欠番の個数で降りる向きを決める。
    std::optional<T> kth_missing(std::uint64_t k, T mask = 0) const {
        if (k > limit || std::uint64_t(distinct_size()) > limit - k) return std::nullopt;
        if (empty()) return T(k);
        U m = transform(mask);
        int p = root;
        while (p >= 0) {
            const Branch& b = branches[p];
            U f = b.flag();
            U mid = U(b.pivot ^ (m & ~(f | (f - 1))));
            int d = b.side(m);
            int a = distinct(b.child[d]);
            if (k >= std::uint64_t(mid) - a) {
                k += a;
                d ^= 1;
            }
            p = b.child[d];
        }
        return T(k + (k >= std::uint64_t(leaves[~p].key ^ m)));
    }
    std::uint64_t mex(T mask = 0) const {
        auto x = kth_missing(0, mask);
        return x ? std::uint64_t(*x) : std::uint64_t(distinct_size());
    }
    template<class F>
    void for_each(F&& f, T mask = 0) const {
        if (!empty()) visit(root, transform(mask), f);
    }
    std::vector<std::pair<T, int>> items(T mask = 0) const {
        std::vector<std::pair<T, int>> a;
        a.reserve(distinct_size());
        for_each([&](T x, int c) { a.emplace_back(x, c); }, mask);
        return a;
    }
    std::vector<T> to_vector(T mask = 0) const {
        std::vector<T> a;
        a.reserve(size());
        for_each([&](T x, int c) { a.insert(a.end(), c, x); }, mask);
        return a;
    }
};

#endif // BinaryTrie_HPP
