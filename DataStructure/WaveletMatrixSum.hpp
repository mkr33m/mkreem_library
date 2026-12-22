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
        rows_.clear();
        key_weights_ = key_weights;
        wm_.build(keys);
        const int h = wm_.levels(), n = size();
        rows_.resize(h + 1);
        rows_[0].reserve(keys.size() + 1);
        rows_[0].emplace_back();
        for (const auto& w : weights) rows_[0].emplace_back(w);
        for (int d = 0; d <= h; ++d) {
            auto& row = rows_[d];
            if (d < h) {
                auto& next = rows_[d + 1];
                next.resize(row.size());
                std::size_t pos[2] = {1, std::size_t(wm_.zero_count(d)) + 1};
                for (int i = 0; i < n; ++i) next[pos[wm_.is_one(d, i)]++] = row[i + 1];
            }
            if constexpr (Dynamic) {
                // 子から親へ一度ずつ足し上げるので各段 O(n)。
                for (std::size_t i = 1; i < row.size(); ++i) {
                    const auto j = i + (i & -i);
                    if (j < row.size()) row[j] += row[i];
                }
            } else {
                for (int i = 0; i < n; ++i) row[i + 1] += row[i];
            }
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

    // 圧縮後の番号が limit 未満の個数と総和を同時に求める。
    std::pair<int, Acc> prefix(int l, int r, int limit) const {
        assert(0 <= l && l <= r && r <= size());
        if (limit == 0 || l == r) return {};
        if (limit == wm_.alphabet_size()) return {r - l, subtotal(0, l, r)};
        int count = 0;
        Acc total{};
        const int h = wm_.levels();
        // 末尾の 0 の段では加算が発生しない。
        const int end = h - __builtin_ctz(unsigned(limit));
        for (int d = 0; d < end && l < r; ++d) {
            auto [a, b] = wm_.split(d, l, r);
            if (limit >> (h - 1 - d) & 1) {
                count += b - a;
                total += subtotal(d + 1, a, b);
                l = wm_.zero_count(d) + (l - a);
                r = wm_.zero_count(d) + (r - b);
            } else {
                l = a;
                r = b;
            }
        }
        return {count, total};
    }

    // 先頭 k 個の和と、次の要素の最下段での位置。降順でも同値の順序を保つ。
    template <bool Descending>
    std::pair<Acc, int> take(int l, int r, int k) const {
        assert(0 <= l && l <= r && r <= size() && 0 <= k && k <= r - l);
        if (k == 0) return {};
        if (k == r - l) return {subtotal(0, l, r), -1};
        Acc total{};
        const int h = wm_.levels();
        for (int d = 0; d < h; ++d) {
            auto [a, b] = wm_.split(d, l, r);
            const int z = wm_.zero_count(d);
            int c = z + (l - a), e = z + (r - b);
            if constexpr (Descending) {
                std::swap(a, c);
                std::swap(b, e);
            }
            if (k < b - a) {
                l = a;
                r = b;
            } else {
                total += subtotal(d + 1, a, b);
                k -= b - a;
                l = c;
                r = e;
            }
        }
        total += subtotal(h, l, l + k);
        return {total, l + k};
    }

    void update(int i, Acc delta) {
        key_weights_ = false;
        for (int d = 0; ; ++d) {
            auto& row = rows_[d];
            for (std::size_t j = i + 1; j < row.size(); j += j & -j) row[j] += delta;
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
    S sum_lt(int l, int r, const T& x) const { return count_sum_lt(l, r, x).second; }
    S sum_le(int l, int r, const T& x) const { return count_sum_le(l, r, x).second; }
    S range_sum(int l, int r, const T& lo, const T& hi) const {
        assert(0 <= l && l <= r && r <= size());
        if (l == r || !(lo < hi)) return S{};
        const int a = wm_.lower_id(lo), b = wm_.lower_id(hi);
        if (a == b) return S{};
        return S(prefix(l, r, b).second - prefix(l, r, a).second);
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
    std::vector<int> pos_;
    WaveletMatrixSum<T, S, Dynamic> wm_;

    int bound(const T& x) const {
        return int(std::lower_bound(xs_.begin(), xs_.end(), x) - xs_.begin());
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
