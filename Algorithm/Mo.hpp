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

inline U64 hilbert(unsigned x, unsigned y, int depth) {
    U64 key = 0;
    for (int i = depth - 1; i >= 0; --i) {
        unsigned a = (x >> i) & 1, b = (y >> i) & 1;
        key = (key << 2) | ((3 * a) ^ b);
        if (!b) {
            // 次に参照するのは下位 i ビットのみ。
            if (a) { x = ~x; y = ~y; }
            std::swap(x, y);
        }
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
void radix_sort(std::vector<T>& a) {
    constexpr int digit = 11, bins = 1 << digit;
    U64 diff = 0;
    for (auto x : a) diff |= key_of(x) ^ key_of(a.front());
    std::vector<T> tmp(a.size());
    for (int shift = 0; diff; shift += digit, diff >>= digit) {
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
void sort_keys(std::vector<T>& a) {
    if (std::is_sorted(a.begin(), a.end())) return;
    if (a.size() < 4096) std::sort(a.begin(), a.end());
    else radix_sort(a);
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
        const int m = std::min(count, 512);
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
            for (double f : {1., 1.25, .75, 1.5, .5, 2., .25}) {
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
        const int m = size(), id_bits = bits(m - 1);
        order_.resize(m);
        // 通常は ID まで 64 bit に収める。大きな座標では ID を別に持つ。
        if (2 * order.depth + 1 + id_bits <= 64) {
            std::vector<U64> keys(m);
            for (int i = 0; i < m; ++i) keys[i] = (order.key(queries_[i]) << id_bits) | i;
            sort_keys(keys);
            for (int i = 0; i < m; ++i) order_[i] = int(keys[i] & ((U64(1) << id_bits) - 1));
        } else {
            std::vector<Entry> keys(m);
            for (int i = 0; i < m; ++i) keys[i] = {order.key(queries_[i]), i};
            sort_keys(keys);
            for (int i = 0; i < m; ++i) order_[i] = keys[i].id;
        }
        path_.resize(m);
        for (int i = 0; i < m; ++i) path_[i] = queries_[order_[i]];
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

    void optimize() {
        const int m = size();
        if (m < 2) return;
        if (reversal_delta(path_.front(), path_.back()) < 0) {
            std::reverse(order_.begin(), order_.end());
            std::reverse(path_.begin(), path_.end());
        }
        // 2～4 個の区間を反転する。両端固定なら方向別コストの差は相殺される。
        // 同一区間の間を切っても三角不等式により改善しないため、重複は分離しない。
        for (int i = 1; i < m - 2; ++i) {
            const Range a = path_[i - 1], b = path_[i];
            if (a == b) continue;
            double before = cost_.distance(a, b);
            for (int k = 2; k <= 4 && k < m - i; ++k) {
                const Range c = path_[i + k - 1], d = path_[i + k];
                if (c == d) continue;
                if (cost_.distance(a, c) + cost_.distance(b, d) < before + cost_.distance(c, d)) {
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
        arrange(choose());
        if (kind_ == MoOrder::Auto) {
            // 標本が極端に偏った場合にも、幅を自動指定したときの最悪計算量を保つ。
            if (!width_ && moves() > 4.0 * n_ * std::sqrt(size()) + size()) {
                const int b = std::max(1, int(n_ / std::sqrt(size())));
                arrange({MoOrder::Snake, b, bits(n_)});
            }
            optimize();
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

#endif // Mo_HPP
