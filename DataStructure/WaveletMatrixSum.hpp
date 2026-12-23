#ifndef WaveletMatrixSum_HPP
#define WaveletMatrixSum_HPP

#include "WaveletMatrix.hpp"

#include <algorithm>
#include <cassert>
#include <climits>
#include <cstddef>
#include <stdexcept>
#include <tuple>
#include <type_traits>
#include <utility>
#include <vector>

namespace wavelet_sum_detail {

// 途中の部分和や set の差分だけが符号付きの範囲を超える場合にも対応する。
template <class S, bool = std::is_integral_v<S> && std::is_signed_v<S>>
struct Storage { using type = S; };
template <class S>
struct Storage<S, true> { using type = std::make_unsigned_t<S>; };
#ifdef __SIZEOF_INT128__
template <>
struct Storage<__int128, false> { using type = unsigned __int128; };
#endif

} // namespace wavelet_sum_detail

// キー列は固定。各段の安定分割後の順で累積和または Fenwick 木を持つ。
template <class T, class S = long long, bool Dynamic = false>
class WaveletMatrixSum {
    using Acc = typename wavelet_sum_detail::Storage<S>::type;
    CompressedWaveletMatrix<T> wm_;
    std::vector<std::vector<Acc>> rows_;
    bool key_weights_ = true;

    template <class W>
    void build_rows(const std::vector<T>& keys, const std::vector<W>& weights, bool key_weights) {
        assert(keys.size() == weights.size());
        key_weights_ = key_weights;
        wm_.build(keys);
        const int h = wm_.levels(), n = size();
        rows_.resize(h + 1);
        // 根と最下段以外は 0 側の区間和だけで十分。1 側の和は親との差になる。
        std::vector<Acc> cur;
        cur.reserve(keys.size());
        for (const auto& w : weights) cur.emplace_back(w);
        std::vector<Acc> ones(h ? keys.size() : 0);
        for (int d = 0; d <= h; ++d) {
            auto& row = rows_[d];
            const int m = d && d < h ? wm_.zero_count(d - 1) : n;
            row.resize(std::size_t(m) + 1);
            row[0] = Acc{};
            if constexpr (Dynamic) {
                std::copy_n(cur.begin(), m, row.begin() + 1);
                for (std::size_t i = 1; i < row.size(); ++i) {
                    const auto j = i + (i & -i);
                    if (j < row.size()) row[j] += row[i];
                }
            } else {
                Acc sum{};
                for (int i = 0; i < m; ++i) {
                    sum += cur[i];
                    row[i + 1] = sum;
                }
            }
            if (d == h) break;
            int p = 0, q = 0;
            for (int i = 0; i < n; ++i) {
                const int high = wm_.is_one(d, i);
                // 0 は読み終えた領域を再利用。不要な側は次の要素で上書きする。
                const Acc w = cur[i];
                cur[p] = ones[q] = w;
                p += 1 - high;
                q += high;
            }
            std::copy_n(ones.begin(), q, cur.begin() + p);
        }
    }

    Acc subtotal(int d, int l, int r) const {
        if (l == r) return {};
        const auto& row = rows_[d];
        if constexpr (!Dynamic) {
            return row[r] - row[l];
        } else {
            // 共通の接頭辞に達した後の加減算は相殺される。
            Acc a{}, b{};
            for (; r > l; r &= r - 1) a += row[r];
            for (; l > r; l &= l - 1) b += row[l];
            return a - b;
        }
    }

    struct Query {
        int l, r, limit, count;
        Acc sum;
    };

    // d 段目で 1 側に降りるとき、0 側の全要素が上限未満と確定する。
    void step(Query& q, int d, int shift) const {
        const auto [a, b] = wm_.split(d, q.l, q.r);
        const int mask = -((q.limit >> shift) & 1);
        const int z = wm_.zero_count(d);
        q.count += (b - a) & mask;
        q.l = mask ? z + (q.l - a) : a;
        q.r = mask ? z + (q.r - b) : b;
        if constexpr (!Dynamic && std::is_integral_v<Acc>) {
            const auto& row = rows_[d + 1];
            q.sum += row[b & mask] - row[a & mask];
        } else {
            if (mask) q.sum += subtotal(d + 1, a, b);
        }
    }

    // 圧縮後の番号が limit 未満の個数と総和を同時に求める。
    std::pair<int, Acc> prefix(int l, int r, int limit) const {
        assert(0 <= l && l <= r && r <= size());
        if (limit == 0 || l == r) return {};
        if (limit == wm_.alphabet_size()) return {r - l, subtotal(0, l, r)};
        const int h = wm_.levels();
        const int end = h - __builtin_ctz(unsigned(limit));
        Query q{l, r, limit, 0, {}};
        for (int d = 0; d < end && q.l < q.r; ++d) step(q, d, h - 1 - d);
        return {q.count, q.sum};
    }

    // 段をそろえて重み表の局所性を高め、独立な rank と表の参照を並行させる。
    template <bool Range, class F>
    auto batch(std::size_t n, F get) const {
        using Result = std::conditional_t<Range, S, std::pair<int, S>>;
        std::vector<Result> out;
        out.reserve(n);
        constexpr int block = 16384;
        std::vector<Query> work;
        constexpr int per_query = Range ? 2 : 1;
        const auto cap = std::min<std::size_t>(n, block / per_query) * per_query;
        work.reserve(cap);
        std::vector<int> ids(cap);
        for (std::size_t start = 0; start < n; ) {
            const int m = int(std::min<std::size_t>(n - start, block / per_query));
            work.clear();
            for (int i = 0; i < m; ++i) {
                auto [l, r, a, b] = get(start + i);
                assert(0 <= l && l <= r && r <= size());
                if (a >= b || l == r) {
                    out.emplace_back();
                    continue;
                }
                if (b < wm_.alphabet_size()) {
                    ids[work.size()] = i;
                    work.push_back({l, r, b, 0, {}});
                    out.emplace_back();
                } else {
                    if constexpr (Range) out.emplace_back(S(subtotal(0, l, r)));
                    else out.emplace_back(r - l, S(subtotal(0, l, r)));
                }
                if constexpr (Range) {
                    if (a) {
                        ids[work.size()] = ~i;
                        work.push_back({l, r, a, 0, {}});
                    }
                }
            }
            for (int d = 0; d < wm_.levels(); ++d) {
                for (auto& q : work) step(q, d, wm_.levels() - 1 - d);
            }
            for (std::size_t j = 0; j < work.size(); ++j) {
                const int i = ids[j];
                if constexpr (Range) {
                    if (i < 0) out[start + ~i] = S(Acc(out[start + ~i]) - work[j].sum);
                    else out[start + i] = S(work[j].sum);
                } else {
                    out[start + i] = {work[j].count, S(work[j].sum)};
                }
            }
            start += m;
        }
        return out;
    }

    template <class, class, bool> friend class RectangleSum;

    // 先頭 k 個の和。昇順では次の要素の最下段での位置も返す。
    template <bool Descending>
    std::pair<Acc, int> take(int l, int r, int k) const {
        assert(0 <= l && l <= r && r <= size() && 0 <= k && k <= r - l);
        if (k == 0) return {};
        if (k == r - l) return {subtotal(0, l, r), -1};
        // 降順では末尾の k 個を残す。境界と同値の要素は後ろから除き、入力順を守る。
        Acc total{};
        if constexpr (Descending) {
            total = subtotal(0, l, r);
            k = r - l - k;
        }
        Acc skipped{};
        const int h = wm_.levels();
        for (int d = 0; d < h; ++d) {
            const auto [a, b] = wm_.split(d, l, r);
            const int z = wm_.zero_count(d);
            if (k < b - a) {
                l = a;
                r = b;
            } else {
                skipped += subtotal(d + 1, a, b);
                k -= b - a;
                if constexpr (Descending) {
                    if (!k) return {total - skipped, -1};
                }
                l = z + (l - a);
                r = z + (r - b);
            }
        }
        if constexpr (Descending) return {total - skipped - subtotal(h, r - k, r), -1};
        skipped += subtotal(h, l, l + k);
        return {skipped, l + k};
    }

    void update(int i, Acc delta) {
        key_weights_ = false;
        for (int d = 0; ; ++d) {
            auto& row = rows_[d];
            // 中間段の 1 側では i + 1 が row.size() 以上なので更新を飛ばす。
            for (unsigned j = unsigned(i) + 1; j < row.size(); j += j & -j) row[j] += delta;
            if (d == wm_.levels()) break;
            const int z = wm_.rank_zero(d, i);
            i = wm_.is_one(d, i) ? wm_.zero_count(d) + (i - z) : z;
        }
    }

    void require_key_weights() const {
        if (!key_weights_) throw std::logic_error("build with keys only and do not update weights");
    }

public:
    WaveletMatrixSum() = default;
    explicit WaveletMatrixSum(const std::vector<T>& keys) { build(keys); }
    WaveletMatrixSum(const std::vector<T>& keys, const std::vector<S>& weights) {
        build(keys, weights);
    }
    template <class W>
    WaveletMatrixSum(const std::vector<T>& keys, const std::vector<W>& weights) {
        build_rows(keys, weights, false);
    }
    void build(const std::vector<T>& keys) { build_rows(keys, keys, true); }
    void build(const std::vector<T>& keys, const std::vector<S>& weights) {
        build_rows(keys, weights, false);
    }
    template <class W>
    void build(const std::vector<T>& keys, const std::vector<W>& weights) {
        build_rows(keys, weights, false);
    }

    const CompressedWaveletMatrix<T>& matrix() const { return wm_; }
    int size() const { return wm_.size(); }
    bool empty() const { return wm_.empty(); }

    S sum(int l, int r) const {
        assert(0 <= l && l <= r && r <= size());
        return S(subtotal(0, l, r));
    }
    std::pair<int, S> count_sum_lt(int l, int r, const T& x) const {
        return prefix(l, r, wm_.lower_id(x));
    }
    std::pair<int, S> count_sum_le(int l, int r, const T& x) const {
        return prefix(l, r, wm_.upper_id(x));
    }
    std::vector<std::pair<int, S>> count_sum_le_batch(
            const std::vector<std::tuple<int, int, T>>& queries) const {
        return batch<false>(queries.size(), [&](std::size_t i) {
            const auto& [l, r, x] = queries[i];
            return std::make_tuple(l, r, 0, wm_.upper_id(x));
        });
    }
    S sum_lt(int l, int r, const T& x) const { return count_sum_lt(l, r, x).second; }
    S sum_le(int l, int r, const T& x) const { return count_sum_le(l, r, x).second; }
    S range_sum(int l, int r, const T& lo, const T& hi) const {
        assert(0 <= l && l <= r && r <= size());
        if (l == r || !(lo < hi)) return S{};
        const int a = wm_.lower_id(lo), b = wm_.lower_id(hi);
        if (a == b) return S{};
        if (!a) return S(prefix(l, r, b).second);
        if (b == wm_.alphabet_size()) return S(subtotal(0, l, r) - prefix(l, r, a).second);
        const int h = wm_.levels();
        // 共通の上位ビットでは加算分が相殺される。分岐後は両端を並行してたどる。
        int d = 0;
        for (int common = h - wavelet_detail::width(unsigned(a ^ b)); d < common; ++d) {
            auto [u, v] = wm_.split(d, l, r);
            if ((a >> (h - 1 - d)) & 1) {
                l = wm_.zero_count(d) + (l - u);
                r = wm_.zero_count(d) + (r - v);
            } else {
                l = u;
                r = v;
            }
            if (l == r) return S{};
        }
        Query left{l, r, a, 0, {}}, right{l, r, b, 0, {}};
        const int end = h - __builtin_ctz(unsigned(a | b));
        for (; d < end; ++d) {
            step(left, d, h - 1 - d);
            step(right, d, h - 1 - d);
        }
        return S(right.sum - left.sum);
    }
    S sum_smallest(int l, int r, int k) const { return S(take<false>(l, r, k).first); }
    S sum_largest(int l, int r, int k) const { return S(take<true>(l, r, k).first); }
    S sum_kth(int l, int r, int a, int b) const {
        assert(0 <= l && l <= r && r <= size() && 0 <= a && a <= b && b <= r - l);
        if (a == b) return S{};
        return S(take<false>(l, r, b).first - take<false>(l, r, a).first);
    }

    // キー列だけで構築し、以後重みを更新していない場合に限る。
    S abs_sum(int l, int r, const T& x) const {
        require_key_weights();
        auto [k, below] = prefix(l, r, wm_.lower_id(x));
        const Acc total = subtotal(0, l, r);
        return S((Acc(x) * unsigned(k) - below) + (total - below - Acc(x) * unsigned(r - l - k)));
    }
    S median_cost(int l, int r) const {
        assert(0 <= l && l <= r && r <= size());
        require_key_weights();
        if (r - l <= 1) return S{};
        // 大きい半分の和 − 小さい半分の和。奇数個なら中央の 1 個を除く。
        auto [half, pos] = take<false>(l, r, (r - l) / 2);
        Acc cost = subtotal(0, l, r) - half - half;
        if ((r - l) & 1) cost = cost - subtotal(wm_.levels(), pos, pos + 1);
        return S(cost);
    }

    void add(int i, const S& delta) {
        static_assert(Dynamic, "set Dynamic = true for point updates");
        assert(0 <= i && i < size());
        update(i, Acc(delta));
    }
    void set(int i, const S& weight) {
        static_assert(Dynamic, "set Dynamic = true for point updates");
        assert(0 <= i && i < size());
        update(i, Acc(weight) - subtotal(0, i, i + 1));
    }
};

// x 順で並べた点の y をキーにする。更新は入力順の点番号で指定する。
template <class T, class S = long long, bool Dynamic = false>
class RectangleSum {
    std::vector<T> xs_;
    wavelet_detail::BucketIndex<T> bounds_;
    std::vector<int> pos_;
    WaveletMatrixSum<T, S, Dynamic> wm_;

    int bound(const T& x) const {
        return bounds_.template find<false>(xs_, x);
    }

public:
    RectangleSum() = default;
    explicit RectangleSum(const std::vector<std::tuple<T, T, S>>& points) { build(points); }

    void build(const std::vector<std::tuple<T, T, S>>& points) {
        if (points.size() > INT_MAX) throw std::length_error("too many points");
        const int n = int(points.size());
        xs_.clear();
        xs_.reserve(n);
        for (const auto& p : points) xs_.push_back(std::get<0>(p));
        const auto order = wavelet_detail::sorted_indices(xs_);
        xs_.clear();
        if constexpr (Dynamic) pos_.resize(n);
        std::vector<T> ys;
        std::vector<S> weights;
        ys.reserve(n);
        weights.reserve(n);
        for (int i : order) {
            const auto& [x, y, w] = points[i];
            if constexpr (Dynamic) pos_[i] = int(xs_.size());
            xs_.push_back(x);
            ys.push_back(y);
            weights.push_back(w);
        }
        bounds_.build(xs_);
        wm_.build(ys, weights);
    }
    int size() const { return wm_.size(); }
    bool empty() const { return wm_.empty(); }
    int count(const T& xl, const T& yl, const T& xr, const T& yr) const {
        if (!(xl < xr) || !(yl < yr)) return 0;
        return wm_.matrix().range_freq(bound(xl), bound(xr), yl, yr);
    }
    S sum(const T& xl, const T& yl, const T& xr, const T& yr) const {
        if (!(xl < xr) || !(yl < yr)) return S{};
        return wm_.range_sum(bound(xl), bound(xr), yl, yr);
    }
    std::vector<S> sum_batch(const std::vector<std::tuple<T, T, T, T>>& queries) const {
        return wm_.template batch<true>(queries.size(), [&](std::size_t i) {
            const auto& [xl, yl, xr, yr] = queries[i];
            if (!(xl < xr) || !(yl < yr)) return std::make_tuple(0, 0, 0, 0);
            return std::make_tuple(bound(xl), bound(xr), wm_.matrix().lower_id(yl),
                                   wm_.matrix().lower_id(yr));
        });
    }
    void add(int i, const S& delta) {
        static_assert(Dynamic, "set Dynamic = true for point updates");
        assert(0 <= i && i < size());
        wm_.add(pos_[i], delta);
    }
    void set(int i, const S& weight) {
        static_assert(Dynamic, "set Dynamic = true for point updates");
        assert(0 <= i && i < size());
        wm_.set(pos_[i], weight);
    }
};

#endif // WaveletMatrixSum_HPP
