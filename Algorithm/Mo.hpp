#ifndef Mo_HPP
#define Mo_HPP

#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <limits>
#include <numeric>
#include <optional>
#include <type_traits>
#include <utility>
#include <vector>
#include "../DataStructure/FenwickTree.hpp"

enum class MoOrder { Snake, Hilbert, Morton, Auto };

namespace mo_detail {
using U64 = std::uint64_t;
struct Range {
    int l, r;
    bool operator==(Range x) const { return l == x.l && r == x.r; }
};

inline int bits(unsigned x) {
    int b = 0;
    while (x) { ++b; x >>= 1; }
    return b;
}

// x の各ビットを偶数ビット目に分散する。
inline U64 spread(U64 x) {
    x = (x | (x << 16)) & 0x0000ffff0000ffffULL;
    x = (x | (x << 8)) & 0x00ff00ff00ff00ffULL;
    x = (x | (x << 4)) & 0x0f0f0f0f0f0f0f0fULL;
    x = (x | (x << 2)) & 0x3333333333333333ULL;
    return (x | (x << 1)) & 0x5555555555555555ULL;
}

// 4 桁まとめて状態遷移する。向きは座標交換と両軸反転の 2 ビット。
struct HilbertTable {
    std::uint16_t next[4][256]{};
    constexpr HilbertTable() {
        for (unsigned state = 0; state < 4; ++state) {
            for (unsigned xy = 0; xy < 256; ++xy) {
                unsigned dir = state, key = 0;
                for (int i = 3; i >= 0; --i) {
                    unsigned a = ((xy >> (i + 4)) & 1) ^ (dir >> 1);
                    unsigned b = ((xy >> i) & 1) ^ (dir >> 1);
                    if (dir & 1) { unsigned t = a; a = b; b = t; }
                    key = (key << 2) | ((3 * a) ^ b);
                    if (!b) dir ^= 1 | (a << 1);
                }
                next[state][xy] = (dir << 8) | key;
            }
        }
    }
};

inline U64 hilbert(unsigned x, unsigned y, int depth) {
    static constexpr HilbertTable table{};
    // 先頭に補った 0 の桁が奇数個なら、あらかじめ座標を交換する。
    unsigned dir = depth & 1;
    U64 key = 0;
    for (int i = (depth + 3) / 4 * 4 - 4; i >= 0; i -= 4) {
        unsigned xy = (((x >> i) & 15) << 4) | ((y >> i) & 15);
        unsigned v = table.next[dir][xy];
        dir = v >> 8;
        key = (key << 8) | (v & 255);
    }
    return key;
}

struct Ordering {
    MoOrder kind;
    int width, depth, offset_bits;
    bool transpose;

    Ordering(MoOrder kind, int width, int depth, bool transpose = false)
        : kind(kind), width(width), depth(depth), offset_bits(std::min(depth, bits(width - 1))), transpose(transpose) {}

    U64 key(Range q) const {
        unsigned x = transpose ? q.r : q.l, y = transpose ? q.l : q.r;
        if (kind == MoOrder::Hilbert) return hilbert(x, y, depth);
        if (kind == MoOrder::Morton) return spread(x) | (spread(y) << 1);
        const unsigned b = x / width;
        if (b & 1) y ^= (1u << depth) - 1;
        // 同一ブロック・同一右端では左端も揃え、重複区間を連続させる。
        return (((U64(b) << depth) | y) << offset_bits) | (x - b * width);
    }
};

struct Entry {
    U64 key;
    int id;
    bool operator<(const Entry& x) const { return key < x.key; }
};
inline U64 key_of(Entry x) { return x.key; }
inline U64 key_of(U64 x) { return x; }

// 安定な LSD 基数ソート。変化しない上位桁・単一値の桁を飛ばす。
template<class T>
void radix_sort(std::vector<T>& a, int first_bit = 0) {
    constexpr int digit = 11, bins = 1 << digit;
    U64 diff = 0;
    for (auto x : a) diff |= key_of(x) ^ key_of(a.front());
    // 登録順の ID は既に整列済み。安定性により下位 first_bit 桁を省略できる。
    diff >>= first_bit;
    if (!diff) return;
    std::vector<T> tmp(a.size());
    for (int shift = first_bit; diff; shift += digit, diff >>= digit) {
        if (!(diff & (bins - 1))) continue;
        unsigned pos[bins]{};
        auto index = [shift](T x) { return (key_of(x) >> shift) & (bins - 1); };
        for (auto x : a) ++pos[index(x)];
        unsigned sum = 0;
        for (auto& p : pos) {
            unsigned count = p;
            p = sum;
            sum += count;
        }
        for (auto x : a) tmp[pos[index(x)]++] = x;
        a.swap(tmp);
    }
}

template<class T>
void sort_keys(std::vector<T>& a, int first_bit = 0) {
    if (std::is_sorted(a.begin(), a.end())) return;
    if (a.size() < 4096) std::sort(a.begin(), a.end());
    else radix_sort(a, first_bit);
}

// 通常は ID まで 64 bit に収める。大きな座標では ID を別に持つ。
template<class Key>
void sort_ids(std::vector<int>& ids, int depth, Key key) {
    const int n = int(ids.size()), id_bits = bits(n - 1);
    if (2 * depth + 1 + id_bits <= 64) {
        std::vector<U64> keys(n);
        for (int i = 0; i < n; ++i) keys[i] = (key(i) << id_bits) | i;
        sort_keys(keys, id_bits);
        for (int i = 0; i < n; ++i) ids[i] = int(keys[i] & ((U64(1) << id_bits) - 1));
    } else {
        std::vector<Entry> keys(n);
        for (int i = 0; i < n; ++i) keys[i] = {key(i), i};
        sort_keys(keys);
        for (int i = 0; i < n; ++i) ids[i] = keys[i].id;
    }
}

struct Cost {
    double al = 1, ar = 1, dl = 1, dr = 1;

    double operator()(Range a, Range b) const {
        return std::abs(a.l - b.l) * (a.l > b.l ? al : dl)
             + std::abs(a.r - b.r) * (a.r < b.r ? ar : dr);
    }
    // 向きを反転したときの差は両端だけで決まる。
    double potential(Range q) const {
        return (dl - al) * q.l + (ar - dr) * q.r;
    }
    double distance(Range a, Range b) const {
        return (al + dl) * std::abs(a.l - b.l) + (ar + dr) * std::abs(a.r - b.r);
    }
};

class Plan {
    int n_, width_ = 0;
    MoOrder kind_ = MoOrder::Auto;
    Cost cost_;
    bool start_at_query_ = false, built_ = false;
    std::vector<Range> queries_, path_;
    std::vector<int> order_;

    Range start(Range first) const {
        if (!start_at_query_) return {0, 0};
        int i = cost_.ar <= cost_.al ? first.l : first.r;
        return {i, i};
    }
    double reversal_delta(Range first, Range last) const {
        return cost_(start(last), last) - cost_(start(first), first)
             + cost_.potential(first) - cost_.potential(last);
    }

    Ordering choose() const {
        const int depth = bits(n_), count = size();
        const int base = width_ ? width_ : std::max(1, int(n_ / std::sqrt(count)));
        if (kind_ != MoOrder::Auto) return {kind_, base, depth};
        Ordering best(MoOrder::Snake, base, depth);
        if (count <= 64 || n_ == 0) return best;

        // 層化抽出した小標本だけで幅・左右反転・曲線順を比較する。
        const int m = std::min(256, 32 + count / 32);
        std::vector<Range> sample(m);
        std::vector<Entry> keys(m);
        int min_l = n_, max_l = 0, min_r = n_, max_r = 0, shortest = n_, longest = 0;
        for (int i = 0; i < m; ++i) {
            Range q = sample[i] = queries_[((2LL * i + 1) * count) / (2 * m)];
            min_l = std::min(min_l, q.l);
            max_l = std::max(max_l, q.l);
            min_r = std::min(min_r, q.r);
            max_r = std::max(max_r, q.r);
            shortest = std::min(shortest, q.r - q.l);
            longest = std::max(longest, q.r - q.l);
        }
        double best_score = std::numeric_limits<double>::infinity();
        auto consider = [&](Ordering order, int actual) {
            for (int i = 0; i < m; ++i) keys[i] = {order.key(sample[i]), i};
            std::sort(keys.begin(), keys.end());
            Range first = sample[keys.front().id], prev = start(first);
            double score = 0;
            for (auto k : keys) {
                Range cur = sample[k.id];
                score += cost_(prev, cur);
                prev = cur;
            }
            score += std::min(0.0, reversal_delta(first, prev));
            if (score < best_score) {
                best_score = score;
                best = Ordering(order.kind, actual, depth, order.transpose);
            }
        };

        double x = max_l - min_l + 1.0, y = max_r - min_r + 1.0;
        double area = std::min(x * y, std::max(x, y) * (longest - shortest + 1.0));
        auto clamp_width = [&](double b) { return int(std::clamp(b, 1.0, double(n_))); };
        for (bool flip : {false, true}) {
            if (width_) {
                consider({MoOrder::Snake, width_, depth, flip}, width_);
                continue;
            }
            double a = cost_.al + cost_.dl, b = cost_.ar + cost_.dr;
            if (flip) std::swap(a, b);
            const double scale = std::sqrt(area * (a == 0 ? double(n_) * n_ : b / a));
            int prev = 0;
            for (double f : {1.25, 1.5, 1., .75, 2.}) {
                int w = clamp_width(f * scale / std::sqrt(m));
                if (w == prev) continue;
                prev = w;
                consider({MoOrder::Snake, w, depth, flip}, clamp_width(f * scale / std::sqrt(count)));
            }
        }
        if (!width_) {
            consider({MoOrder::Hilbert, 1, depth}, 1);
            consider({MoOrder::Morton, 1, depth}, 1);
        }
        return best;
    }

    void arrange(Ordering order) {
        const int m = size();
        order_.resize(m);
        sort_ids(order_, order.depth, [&](int i) { return order.key(queries_[i]); });
        path_.resize(m);
        for (int i = 0; i < m; ++i) path_[i] = queries_[order_[i]];
    }

    // 同一区間はどの順序でも連続する。重複が多い場合は、異なる区間の数に
    // 合わせて幅を選び直し、重複のまとまりを崩さず局所探索する。
    bool regroup() {
        if (size() < 128 || width_) return false;
        int repeats = 0;
        for (int i = 1; i < size(); ++i) repeats += path_[i] == path_[i - 1];
        if (repeats < size() / 2) return false;
        Plan unique(n_);
        unique.cost_ = cost_;
        unique.start_at_query_ = start_at_query_;
        unique.reserve(size() - repeats);
        std::vector<int> begin;
        begin.reserve(size() - repeats + 1);
        for (int i = 0; i < size(); ++i) {
            if (i && path_[i] == path_[i - 1]) continue;
            begin.push_back(i);
            unique.queries_.push_back(path_[i]);
        }
        begin.push_back(size());
        const auto& permutation = unique.get_order();
        std::vector<int> ids;
        ids.reserve(size());
        for (int i : permutation)
            ids.insert(ids.end(), order_.begin() + begin[i], order_.begin() + begin[i + 1]);
        order_.swap(ids);
        for (int i = 0; i < size(); ++i) path_[i] = queries_[order_[i]];
        return true;
    }

    long long moves() const {
        if (empty()) return 0;
        Range prev = start(path_.front());
        long long moves = 0;
        for (Range q : path_) {
            moves += std::abs(q.l - prev.l);
            moves += std::abs(q.r - prev.r);
            prev = q;
        }
        return moves;
    }

    // 両端がそれぞれ単調なら、登録順とその逆順で端点の往復を避けられる。
    bool monotone() const {
        int dl = queries_.front().l <= queries_.back().l ? 1 : -1;
        int dr = queries_.front().r <= queries_.back().r ? 1 : -1;
        for (int i = 1; i < size(); ++i) {
            if ((queries_[i].l - queries_[i-1].l) * dl < 0 ||
                (queries_[i].r - queries_[i-1].r) * dr < 0) return false;
        }
        return true;
    }

    void orient() {
        const int m = size();
        if (m < 2) return;
        if (reversal_delta(path_.front(), path_.back()) < 0) {
            std::reverse(order_.begin(), order_.end());
            std::reverse(path_.begin(), path_.end());
        }
    }

    template<class Distance>
    void optimize(Distance distance) {
        const int m = size();
        // 2～4 個の区間を反転する。両端固定なら方向別コストの差は相殺される。
        // 同一区間の間を切っても三角不等式により改善しないため、重複は分離しない。
        for (int i = 1; i < m - 2; ++i) {
            const Range a = path_[i - 1], b = path_[i];
            if (a == b) continue;
            auto before = distance(a, b);
            for (int k = 2; k <= 4 && k < m - i; ++k) {
                const Range c = path_[i + k - 1], d = path_[i + k];
                if (c == d) continue;
                if (distance(a, c) + distance(b, d) < before + distance(c, d)) {
                    std::reverse(path_.begin() + i, path_.begin() + i + k);
                    std::reverse(order_.begin() + i, order_.begin() + i + k);
                    break;
                }
            }
        }
    }

public:
    explicit Plan(int n) : n_(n) { assert(n >= 0); }
    void reserve(int q) {
        assert(q >= 0);
        queries_.reserve(q);
        order_.reserve(q);
        path_.reserve(q);
    }
    int size() const { return int(queries_.size()); }
    bool empty() const { return queries_.empty(); }
    void clear() {
        queries_.clear();
        order_.clear();
        path_.clear();
        built_ = false;
    }
    void add_query(int l, int r) {
        assert(0 <= l && l <= r && r <= n_ && size() < std::numeric_limits<int>::max());
        queries_.push_back({l, r});
        built_ = false;
    }
    void set_order(MoOrder kind) { kind_ = kind; built_ = false; }
    void set_block_size(int b) {
        assert(b >= 0);
        width_ = b;
        built_ = false;
    }
    void set_move_cost(int al, int ar, int dl, int dr) {
        assert(al >= 0 && ar >= 0 && dl >= 0 && dr >= 0);
        cost_ = {double(al), double(ar), double(dl), double(dr)};
        built_ = false;
    }
    void set_move_cost(int left, int right) { set_move_cost(left, right, left, right); }
    void set_start_from_first(bool enable) { start_at_query_ = enable; built_ = false; }

    void build() {
        if (built_ || empty()) return;
        if (kind_ == MoOrder::Auto && !width_ && monotone()) {
            order_.resize(size());
            std::iota(order_.begin(), order_.end(), 0);
            path_ = queries_;
            orient();
            built_ = true;
            return;
        }
        arrange(choose());
        if (kind_ == MoOrder::Auto && !regroup()) {
            // 標本が極端に偏った場合にも、幅を自動指定したときの最悪計算量を保つ。
            if (!width_ && moves() > 4.0 * n_ * std::sqrt(size()) + size()) {
                const int b = std::max(1, int(n_ / std::sqrt(size())));
                arrange({MoOrder::Snake, b, bits(n_)});
            }
            orient();
            if (cost_.al + cost_.dl == cost_.ar + cost_.dr) {
                optimize([](Range a, Range b) {
                    return U64(std::abs(a.l - b.l)) + std::abs(a.r - b.r);
                });
            } else {
                optimize([&](Range a, Range b) { return cost_.distance(a, b); });
            }
        }
        built_ = true;
    }

    const std::vector<int>& get_order() { build(); return order_; }
    long long get_move_count() { build(); return moves(); }

protected:
    template<class Move, class Out>
    Range visit(Move&& move, Out& output) {
        build();
        if (empty()) return {0, 0};
        Range cur = start(path_.front());
        for (int i = 0; i < size(); ++i) {
            const Range q = path_[i];
            move(cur, q);
            cur = q;
            output(order_[i]);
        }
        return cur;
    }
};

template<bool Reverse, class F, std::size_t... I>
inline void chunk(F& f, int first, std::index_sequence<I...>) {
    (static_cast<void>(f(Reverse ? first - 1 - int(I) : first + int(I))), ...);
}

template<int K, bool Reverse, class F>
inline void apply(F& f, int l, int r) {
    static_assert(K == 1 || K == 2 || K == 4 || K == 8, "unsupported Mo unroll factor");
    if constexpr (K > 1) {
        if (l >= r) return;
        while (r - l >= K) {
            chunk<Reverse>(f, Reverse ? r : l, std::make_index_sequence<K>{});
            if constexpr (Reverse) r -= K;
            else l += K;
        }
    }
    if constexpr (Reverse) {
        while (r > l) f(--r);
    } else {
        while (l < r) f(l++);
    }
}

// 先に両端を広げる。空区間や互いに離れた区間でも区間外を削除しない。
template<int K, class A, class B, class C, class D>
inline void move_range(Range a, Range b, A& al, B& ar, C& dl, D& dr) {
    if constexpr (K == 0) {
        if (b.l < a.l) al(b.l, a.l);
        if (a.r < b.r) ar(a.r, b.r);
        if (a.l < b.l) dl(a.l, b.l);
        if (b.r < a.r) dr(b.r, a.r);
    } else {
        apply<K, true>(al, b.l, a.l);
        apply<K, false>(ar, a.r, b.r);
        apply<K, false>(dl, a.l, b.l);
        apply<K, true>(dr, b.r, a.r);
    }
}

template<class Solver, class Get>
auto collect(Solver& solver, Get& get) {
    using T = std::decay_t<decltype(get())>;
    const int n = solver.size();
    if constexpr (std::is_default_constructible_v<T> && std::is_move_assignable_v<T>) {
        std::vector<T> ans(n);
        solver.solve([&](int id) { ans[id] = get(); });
        return ans;
    } else {
        std::vector<std::optional<T>> tmp(n);
        solver.solve([&](int id) { tmp[id].emplace(get()); });
        std::vector<T> ans;
        ans.reserve(n);
        for (auto& x : tmp) ans.emplace_back(std::move(*x));
        return ans;
    }
}
} // namespace mo_detail

// 2 引数形式では左右で同じオブジェクトを使う。move-only な関数も保持できる。
template<class A, class B, class C = std::nullptr_t, class D = std::nullptr_t>
struct Mo : mo_detail::Plan {
private:
    A a_;
    B b_;
    C c_;
    D d_;
    mo_detail::Range last_{0, 0};

    template<int K, class Out>
    void run(Out& output) {
        if (empty()) return;
        last_ = visit([&](mo_detail::Range x, mo_detail::Range y) {
            if constexpr (std::is_same_v<C, std::nullptr_t>)
                mo_detail::move_range<K>(x, y, a_, a_, b_, b_);
            else
                mo_detail::move_range<K>(x, y, a_, b_, c_, d_);
        }, output);
    }

    decltype(auto) del_left() {
        if constexpr (std::is_same_v<C, std::nullptr_t>) return (b_);
        else return (c_);
    }

public:
    Mo(int n, A add, B del)
        : Plan(n), a_(std::forward<A>(add)), b_(std::forward<B>(del)), c_(nullptr), d_(nullptr) {}
    Mo(int n, A al, B ar, C dl, D dr)
        : Plan(n), a_(std::forward<A>(al)), b_(std::forward<B>(ar)),
          c_(std::forward<C>(dl)), d_(std::forward<D>(dr)) {}

    template<class Out>
    void solve(Out&& output) { run<4>(output); }
    template<int K, class Out>
    void solve_unrolled(Out&& output) {
        static_assert(K > 0, "use solve_batch for ranges");
        run<K>(output);
    }
    template<class Out>
    void solve_batch(Out&& output) { run<0>(output); }
    template<class Get>
    auto solve_all(Get&& get) { return mo_detail::collect(*this, get); }

    // solve は従来どおり最後の集計を残す。次回の実行前に必要なら呼ぶ。
    void reset() {
        mo_detail::apply<1, false>(del_left(), last_.l, last_.r);
        last_ = {0, 0};
    }
    void reset_batch() {
        if (last_.l < last_.r) del_left()(last_.l, last_.r);
        last_ = {0, 0};
    }
};

namespace mo_detail {
// 等しい値は出現順に並べる。
template<class T>
std::vector<int> stable_order(const std::vector<T>& a) {
    const int n = int(a.size());
    std::vector<int> p(n);
    if (!n) return p;
    if constexpr (std::is_integral_v<T> && sizeof(T) <= 4) {
        const int shift = bits(n - 1);
        const unsigned sign = std::is_signed_v<T> ? 1u << 31 : 0;
        std::vector<U64> keys(n);
        for (int i = 0; i < n; ++i) keys[i] = (U64(unsigned(a[i]) ^ sign) << shift) | i;
        sort_keys(keys, shift);
        for (int i = 0; i < n; ++i) p[i] = int(keys[i] & ((U64(1) << shift) - 1));
    } else {
        std::iota(p.begin(), p.end(), 0);
        std::stable_sort(p.begin(), p.end(), [&](int i, int j) { return a[i] < a[j]; });
    }
    return p;
}
} // namespace mo_detail

// 左端を動かすときは同じ値の次の位置、右端なら前の位置だけで変化が決まる。
// 少数なら連続走査し、多数なら重複する位置をまとめて数える。
template<class T>
std::vector<int> mo_range_distinct(const std::vector<T>& a,
        const std::vector<std::pair<int, int>>& queries) {
    assert(a.size() <= std::numeric_limits<int>::max());
    assert(queries.size() <= std::numeric_limits<int>::max());
    if (queries.empty()) return {};
    const int n = int(a.size());
    std::vector<int> prev(n, -1), next(n, n);
    {
        const auto p = mo_detail::stable_order(a);
        for (int i = 1; i < n; ++i) {
            int x = p[i - 1], y = p[i];
            if (!(a[x] < a[y])) {
                prev[y] = x;
                next[x] = y;
            }
        }
    }
    // 最短の再出現間隔以下なら全要素が異なる。どの値の不在区間よりも長ければ全種類が揃う。
    int types = 0, gap = n, absent = 0;
    for (int i = 0; i < n; ++i) {
        if (prev[i] < 0) {
            ++types;
            absent = std::max(absent, i);
        } else gap = std::min(gap, i - prev[i]);
        absent = std::max(absent, next[i] - i - 1);
    }
    std::vector<int> ans(queries.size()), ids;
    ids.reserve(queries.size());
    for (int i = 0; i < int(queries.size()); ++i) {
        auto [l, r] = queries[i];
        assert(0 <= l && l <= r && r <= n);
        if (r - l <= gap) ans[i] = r - l;
        else if (r - l > absent) ans[i] = types;
        else ids.push_back(i);
    }
    if (ids.empty()) return ans;

    // 未確定の区間が多いときは右端を一方向に走査する。
    // 同値の次の出現位置が r 未満になった添字を 1 にし、64 個ごとに個数を管理する。
    if (ids.size() >= 256) {
        std::vector<int> head(a.size() + 1, -1);
        // ans は各右端に対応するクエリの連結リストとして再利用する。
        for (int id : ids) {
            int r = queries[id].second;
            ans[id] = head[r];
            head[r] = id;
        }
        std::vector<mo_detail::U64> mask(n / 64 + 1);
        FenwickTree<int> count(n / 64 + 1);
        int total = 0;
        for (int i = 0; i < n; ++i) {
            const int x = prev[i];
            if (x >= 0) {
                mask[x >> 6] |= mo_detail::U64(1) << (x & 63);
                count.add(x >> 6, 1);
                ++total;
            }
            for (int id = head[i + 1]; id >= 0;) {
                const int l = queries[id].first;
                const auto low = (mo_detail::U64(1) << (l & 63)) - 1;
                int before = count.sum(l >> 6) + __builtin_popcountll(mask[l >> 6] & low);
                const int next_id = ans[id];
                ans[id] = i + 1 - l - (total - before);
                id = next_id;
            }
        }
        return ans;
    }

    int left = 0, right = 0, distinct = 0;
    auto move_left = [&](int l, int r) {
        int count = 0;
        for (int i = l; i < r; ++i) count += next[i] >= right;
        return count;
    };
    auto move_right = [&](int l, int r) {
        int count = 0;
        for (int i = l; i < r; ++i) count += prev[i] < left;
        return count;
    };
    Mo mo(n,
        [&](int l, int r) { distinct += move_left(l, r); left = l; },
        [&](int l, int r) { distinct += move_right(l, r); right = r; },
        [&](int l, int r) { distinct -= move_left(l, r); left = r; },
        [&](int l, int r) { distinct -= move_right(l, r); right = l; });
    mo.reserve(int(ids.size()));
    for (int id : ids) mo.add_query(queries[id].first, queries[id].second);
    mo.solve_batch([&](int id) { ans[ids[id]] = distinct; });
    return ans;
}

// 二次オフライン Mo。端点を 1 動かすたびに木を更新せず、必要な頻度照会をまとめて処理する。
template<class T>
std::vector<long long> mo_range_inversions(const std::vector<T>& a,
        const std::vector<std::pair<int, int>>& queries) {
    assert(a.size() <= std::numeric_limits<int>::max());
    assert(queries.size() <= std::numeric_limits<int>::max());
    const int n = int(a.size()), q = int(queries.size());
    if (!q) return {};
    std::vector<long long> ans(q);
    assert(std::all_of(queries.begin(), queries.end(), [n](auto q) {
        return 0 <= q.first && q.first <= q.second && q.second <= n;
    }));
    if (std::is_sorted(a.begin(), a.end())) return ans;

    // G(t) を [0,t) の転倒数、C(l,r) を i<l, j<r, rank[i]>rank[j] の組数とする。
    // 答えは G(r) + l(l-1)/2 - G(l) - C(l,r)。移動ごとに -C の差を記録する。
    struct Event { int l, r, step; unsigned next; };
    constexpr unsigned none = std::numeric_limits<unsigned>::max();
    std::vector<unsigned> head(a.size() + 1, none);
    std::vector<Event> events;
    events.reserve(2 * queries.size());
    std::vector<long long> delta(q);
    int left = 0, right = 0, step = 0;
    // [0,t) で rank[i] 未満の要素数を i in [l,r) について合計。負号は ~step で表す。
    auto record = [&](int t, int l, int r, int id) {
        if (t == 0) return;
        events.push_back({l, r, id, head[t]});
        head[t] = unsigned(events.size() - 1);
    };
    Mo mo(n,
        [&](int l, int r) { record(right, l, r, step); left = l; },
        [&](int l, int r) {
            delta[step] -= 1LL * left * (r - l);
            record(left, l, r, step);
            right = r;
        },
        [&](int l, int r) { record(right, l, r, ~step); left = r; },
        [&](int l, int r) {
            delta[step] += 1LL * left * (r - l);
            record(left, l, r, ~step);
            right = l;
        });
    mo.reserve(q);
    for (auto [l, r] : queries) mo.add_query(l, r);
    mo.solve_batch([&](int) { ++step; });

    // 同値は出現順に順位を付けるため、i < j では a[i] > a[j] と rank[i] > rank[j] が同値。
    std::vector<int> rank(n);
    {
        const auto p = mo_detail::stable_order(a);
        for (int i = 0; i < n; ++i) rank[p[i]] = i;
    }
    std::vector<long long> prefix(a.size() + 1);
    // 順位 x を追加すると x より大きい順位の答えが 1 増える。ブロック内は最大 32767。
    const int shift = mo_detail::bits(n) / 2;
    const std::size_t width = std::size_t(1) << shift;
    std::vector<int> coarse(((n - 1) >> shift) + 1);
    std::vector<std::uint16_t> fine(coarse.size() * width);
    auto increment = [](auto* data, std::size_t l, std::size_t r) {
        // 端数を分離して固定長の連続加算をベクトル化しやすくする。
        for (; r - l >= 8; l += 8)
            for (int j = 0; j < 8; ++j) ++data[l + j];
        for (; l < r; ++l) ++data[l];
    };
    auto less = [&](int i) {
        const int x = rank[i];
        return coarse[x >> shift] + fine[x];
    };
    for (int i = 0; i < n; ++i) {
        const int x = rank[i], block = x >> shift;
        prefix[i + 1] = prefix[i] + i - less(i);
        increment(fine.data(), x + 1, (block + 1) * width);
        increment(coarse.data(), block + 1, coarse.size());
        for (unsigned e = head[i + 1]; e != none; e = events[e].next) {
            const auto [l, r, id, next] = events[e];
            long long sum = 0;
            for (int j = l; j < r; ++j) sum += less(j);
            if (id < 0) delta[~id] -= sum;
            else delta[id] += sum;
        }
    }
    long long neg_cross = 0;
    step = 0;
    for (int id : mo.get_order()) {
        auto [l, r] = queries[id];
        neg_cross += delta[step++];
        ans[id] = neg_cross + prefix[r] + 1LL * l * (l - 1) / 2 - prefix[l];
    }
    return ans;
}

#endif // Mo_HPP
