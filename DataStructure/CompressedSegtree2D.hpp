#ifndef CompressedSegtree2D_HPP
#define CompressedSegtree2D_HPP

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <limits>
#include <numeric>
#include <optional>
#include <stdexcept>
#include <tuple>
#include <type_traits>
#include <utility>
#include <vector>

#include "detail/Segtree2DBase.hpp"
#include "detail/SegtreeCoordinateIndex.hpp"

// 更新し得る点だけを登録する。op は可換モノイドの演算、e は単位元。
template <typename S, auto op, auto e, typename Coord = long long>
class CompressedSegtree2D {
    using Point = std::pair<Coord, Coord>;
    std::vector<Point> points_; // (x,y) 辞書順の添字が点の ID
    std::vector<Coord> xs_, ys_;
    segtree_detail::CoordinateIndex<Coord> x_index_, y_index_;
    std::vector<int> start_, rank_, left_, y_start_;
    std::vector<S> tree_;
    static constexpr int block_size = 16;
    static_assert(block_size - 1 <= std::numeric_limits<unsigned char>::max());
    std::vector<unsigned char> local_rank_;

    // 異なる x の添字区間 [l,r) と、そのノードでの y の順位区間 [lo,hi)。
    // 同じ y でも x が違えば別の葉にするので、代入でも逆演算は不要。
    struct Slice {
        int l, r, lo, hi;
        unsigned node;
        std::size_t row;
        int mid() const { return l + (r - l) / 2; }
    };

    // 少数の点だけを含む区間はまとめて葉にし、外木の下段を省く。
    bool small(int l, int r) const { return start_[r] - start_[l] <= block_size; }

    int depth(int l, int r) const {
        if (r - l == 1 || small(l, r)) return 0;
        const int m = l + (r - l) / 2;
        return 1 + std::max(depth(l, m), depth(m, r));
    }

    int bound_y(const Coord& y) const {
        const int i = y_index_.bound(ys_, y);
        return y_start_.empty() ? i : y_start_[i];
    }

    template <bool Registered>
    int find_id(const Coord& x, const Coord& y) const {
        const int col = x_index_.template bound<false, Registered>(xs_, x);
        if constexpr (Registered) {
            assert(col < static_cast<int>(xs_.size()) && !(x < xs_[col]) && !(xs_[col] < x));
        } else if (col == static_cast<int>(xs_.size()) || x < xs_[col]) return -1;

        // 各 x に 1 点なら x の順位がそのまま点 ID。複数ならその列の中だけを探す。
        int i = col, end = col + 1;
        if (xs_.size() != points_.size()) {
            i = start_[col];
            end = start_[col + 1];
            if (xs_.size() == 1) {
                i = y_index_.template bound<false, Registered>(ys_, y);
            } else {
                int len = end - i;
                while (len > 1) {
                    const int half = len / 2;
                    i += points_[i + half - 1].second < y ? half : 0;
                    len -= half;
                }
            }
        }
        if constexpr (Registered) {
            assert(i < end && !(points_[i].second < y) && !(y < points_[i].second));
        } else if (i == end || points_[i].second < y || y < points_[i].second) return -1;
        return i;
    }

    Slice root(const Coord& yl, const Coord& yr) const {
        return {0, static_cast<int>(xs_.size()), bound_y(yl), bound_y(yr), 1, 0};
    }

    // 各深さで全ノードの y 列を連結する。左の子に入る先頭 i 点の個数を
    // 0 <= i <= 長さ について持つため、ノードごとに余分に 1 要素を割り当てる。
    std::size_t link_offset(const Slice& s) const {
        return s.row + start_[s.l] + s.node - 1;
    }

    std::pair<Slice, Slice> split(const Slice& s) const {
        const auto p = link_offset(s);
        const int m = s.mid(), a = left_[p + s.lo], b = left_[p + s.hi];
        const auto row = s.row + points_.size();
        return {{s.l, m, a, b, 2 * s.node, row},
                {m, s.r, s.lo - a, s.hi - b, 2 * s.node + 1, row}};
    }

    // 子の y 列をマージしつつ、順位の対応表と各ノードの内側の木を構築する。
    void build(const Slice& s, int* ids, int* tmp, const std::vector<S>& values) {
        const int first = start_[s.l], end = start_[s.r];
        if (s.r - s.l == 1) {
            std::iota(ids + first, ids + end, first);
        } else if (small(s.l, s.r)) {
            std::iota(ids + first, ids + end, first);
            std::sort(ids + first, ids + end, [&](int i, int j) {
                return points_[i].second < points_[j].second;
            });
            for (int i = first; i < end; ++i) local_rank_[ids[i]] = i - first;
        } else {
            const int m = s.mid(), mid = start_[m];
            const auto row = s.row + points_.size();
            build({s.l, m, 0, 0, 2 * s.node, row}, tmp, ids, values);
            build({m, s.r, 0, 0, 2 * s.node + 1, row}, tmp, ids, values);
            auto p = link_offset(s);
            int i = first, j = mid;
            for (int k = first; k < end; ++k) {
                left_[p++] = i - first;
                if (j == end || (i < mid && points_[tmp[i]].second < points_[tmp[j]].second))
                    ids[k] = tmp[i++];
                else
                    ids[k] = tmp[j++];
            }
            left_[p] = mid - first;
        }
        if (values.empty()) return;
        const auto base = 2 * (s.row + first);
        const unsigned n = end - first;
        for (unsigned i = 0; i < n; ++i) tree_[base + n + i] = values[ids[first + i]];
        for (unsigned i = n - 1; i; --i)
            tree_[base + i] = op(tree_[base + 2 * i], tree_[base + 2 * i + 1]);
    }

    void initialize(const std::vector<S>& values) {
        const auto n = points_.size();
        if (n == 0) return;
        if (n > static_cast<std::size_t>(std::numeric_limits<int>::max()))
            throw std::length_error("CompressedSegtree2D: too many points");
        if (points_.capacity() / 2 > n) points_.shrink_to_fit();
        xs_.reserve(n);
        start_.reserve(n + 1);
        for (int i = 0; i < size(); ++i) {
            if (i == 0 || xs_.back() < points_[i].first) {
                xs_.push_back(points_[i].first);
                start_.push_back(i);
            }
        }
        start_.push_back(size());
        if (xs_.size() < n / 2) {
            xs_.shrink_to_fit();
            start_.shrink_to_fit();
        }
        x_index_.build(xs_);
        const auto height = depth(0, static_cast<int>(xs_.size()));
        const std::size_t width = std::size_t(1) << height;
        if (n > tree_.max_size() / 2 / (height + 1) ||
            (height && n > (left_.max_size() - (width - 1)) / height))
            throw std::length_error("CompressedSegtree2D: tree too large");
        if (xs_.size() > 1) local_rank_.resize(n);
        tree_.assign(2 * n * (height + 1), e());
        left_.resize(height * n + width - 1);
        std::vector<int> ids(n);
        rank_.resize(n);
        build({0, static_cast<int>(xs_.size()), 0, 0, 1, 0}, ids.data(), rank_.data(), values);
        ys_.reserve(n);
        for (int i = 0; i < size(); ++i) {
            rank_[ids[i]] = i;
            const auto& y = points_[ids[i]].second;
            // 同じ y の点は木では別の葉。重複がある場合だけ、座標の順位を葉の先頭に戻す。
            if (i && !(ys_.back() < y)) {
                if (y_start_.empty()) {
                    y_start_.reserve(n + 1);
                    y_start_.resize(i);
                    std::iota(y_start_.begin(), y_start_.end(), 0);
                }
            } else {
                if (!y_start_.empty()) y_start_.push_back(i);
                ys_.push_back(y);
            }
        }
        if (!y_start_.empty()) y_start_.push_back(size());
        if (ys_.size() < n / 2) {
            ys_.shrink_to_fit();
            y_start_.shrink_to_fit();
        }
        y_index_.build(ys_);
    }

    template <bool Add>
    void update(int i, const S& value) {
        assert(0 <= i && i < size());
        Slice s{0, static_cast<int>(xs_.size()), rank_[i], 0, 1, 0};
        for (;;) {
            const int first = start_[s.l];
            const auto base = 2 * (s.row + first);
            unsigned k = static_cast<unsigned>(start_[s.r] - first) + s.lo;
            if constexpr (Add) {
                // 同じ値を合成するだけなら兄弟を読まずに済む。
                do {
                    S next = op(tree_[base + k], value);
                    if constexpr (std::is_integral_v<S>) {
                        if (next == tree_[base + k]) break;
                    }
                    tree_[base + k] = std::move(next);
                } while (k >>= 1);
            } else {
                tree_[base + k] = value;
                while (k >>= 1) {
                    S next = op(tree_[base + 2 * k], tree_[base + 2 * k + 1]);
                    if constexpr (std::is_integral_v<S>) {
                        if (next == tree_[base + k]) break;
                    }
                    tree_[base + k] = std::move(next);
                }
            }
            if (s.r - s.l == 1 || small(s.l, s.r)) return;
            const int m = s.mid(), a = left_[link_offset(s) + s.lo];
            const bool right = i >= start_[m];
            s.node = 2 * s.node + right;
            s.row += points_.size();
            if (right) { s.l = m; s.lo -= a; }
            else { s.r = m; s.lo = a; }
        }
    }

    void accumulate(const Slice& s, S& acc) const {
        const int first = start_[s.l];
        const auto base = 2 * (s.row + first);
        segtree2d_detail::for_nodes(start_[s.r] - first, s.lo, s.hi, [&](unsigned k) {
            acc = op(std::move(acc), tree_[base + k]);
        });
    }

    // 端の小区間のみ、辞書順 ID から内木の葉を直接参照する。
    void partial(const Slice& s, int l, int r, S& acc) const {
        const auto base = 2 * s.row + start_[s.l] + start_[s.r]; // 内木の葉の先頭
        for (int i = start_[l]; i < start_[r]; ++i) {
            const int j = local_rank_[i];
            if (s.lo <= j && j < s.hi) acc = op(std::move(acc), tree_[base + j]);
        }
    }

    template <bool Forward, class F>
    int search(const Slice& s, int from, S& acc, F& f) const {
        if (s.lo == s.hi || (Forward ? s.r <= from : s.l >= from)) return -1;
        if (Forward ? from <= s.l : s.r <= from) {
            S next = acc;
            accumulate(s, next);
            if (f(next)) {
                acc = std::move(next);
                return -1;
            }
            if (s.r - s.l == 1) return s.l;
        }
        if (small(s.l, s.r)) {
            const int l = Forward ? std::max(from, s.l) : s.l;
            const int r = Forward ? s.r : std::min(from, s.r);
            for (int c = l; c < r; ++c) {
                const int i = Forward ? c : r - 1 - (c - l);
                partial(s, i, i + 1, acc);
                if (!f(acc)) return i;
            }
            return -1;
        }
        const auto [a, b] = split(s);
        int ans = search<Forward>(Forward ? a : b, from, acc, f);
        return ans >= 0 ? ans : search<Forward>(Forward ? b : a, from, acc, f);
    }

public:
    CompressedSegtree2D() = default;

    explicit CompressedSegtree2D(std::vector<Point> coords) : points_(std::move(coords)) {
        if (!std::is_sorted(points_.begin(), points_.end()))
            std::sort(points_.begin(), points_.end());
        auto end = std::unique(points_.begin(), points_.end(),
                               [](const Point& a, const Point& b) { return !(a < b) && !(b < a); });
        points_.erase(end, points_.end());
        initialize({});
    }

    explicit CompressedSegtree2D(std::vector<std::tuple<Coord, Coord, S>> initial) {
        auto less = [](const auto& a, const auto& b) {
            return std::tie(std::get<0>(a), std::get<1>(a)) < std::tie(std::get<0>(b), std::get<1>(b));
        };
        if (!std::is_sorted(initial.begin(), initial.end(), less))
            std::sort(initial.begin(), initial.end(), less);
        std::vector<S> values;
        points_.reserve(initial.size());
        values.reserve(initial.size());
        for (auto& [x, y, value] : initial) {
            Point p{std::move(x), std::move(y)};
            if (points_.empty() || points_.back() < p) {
                points_.push_back(std::move(p));
                values.push_back(std::move(value));
            } else {
                values.back() = op(values.back(), value);
            }
        }
        initialize(values);
    }

    int size() const { return static_cast<int>(points_.size()); }
    bool empty() const { return points_.empty(); }
    void clear() { std::fill(tree_.begin(), tree_.end(), e()); }

    int id(const Coord& x, const Coord& y) const { return find_id<false>(x, y); }
    bool contains(const Coord& x, const Coord& y) const { return id(x, y) >= 0; }
    Point point(int i) const {
        assert(0 <= i && i < size());
        return points_[i];
    }
    S get(int i) const {
        assert(0 <= i && i < size());
        return tree_[points_.size() + rank_[i]];
    }
    S get(const Coord& x, const Coord& y) const {
        const int i = id(x, y);
        return i < 0 ? e() : get(i);
    }
    void set(int i, const S& value) { update<false>(i, value); }
    void add(int i, const S& value) { update<true>(i, value); }
    void set(const Coord& x, const Coord& y, const S& value) { set(find_id<true>(x, y), value); }
    void add(const Coord& x, const Coord& y, const S& value) { add(find_id<true>(x, y), value); }

    S all_prod() const { return empty() ? e() : tree_[1]; }

    S prod(const Coord& xl, const Coord& xr, const Coord& yl, const Coord& yr) const {
        assert(!(xr < xl) && !(yr < yl));
        if (empty()) return e();
        const int l = x_index_.bound(xs_, xl), r = x_index_.bound(xs_, xr);
        if (l == r) return e();
        auto s = root(yl, yr);
        S acc = e();
        // 両端が同じ子にあればそこへ移り、分かれた後は左右の境界だけをたどる。
        while (s.lo != s.hi) {
            if (l == s.l && r == s.r) {
                accumulate(s, acc);
                break;
            }
            if (small(s.l, s.r)) {
                partial(s, l, r, acc);
                break;
            }
            auto [a, b] = split(s);
            if (r <= a.r) s = a;
            else if (b.l <= l) s = b;
            else {
                while (a.lo != a.hi && a.l != l && !small(a.l, a.r)) {
                    auto [u, v] = split(a);
                    if (l < u.r) { accumulate(v, acc); a = u; }
                    else a = v;
                }
                if (a.l == l) accumulate(a, acc);
                else if (a.lo != a.hi) partial(a, l, a.r, acc);
                while (b.lo != b.hi && b.r != r && !small(b.l, b.r)) {
                    auto [u, v] = split(b);
                    if (v.l < r) { accumulate(u, acc); b = v; }
                    else b = u;
                }
                if (b.r == r) accumulate(b, acc);
                else if (b.lo != b.hi) partial(b, b.l, r, acc);
                break;
            }
        }
        return acc;
    }

    // 条件を初めて満たさなくなる x 座標を返す。全て満たせば nullopt。
    template <class F>
    std::optional<Coord> max_right_x(const Coord& xl, const Coord& yl, const Coord& yr, F f) const {
        assert(!(yr < yl) && f(e()));
        if (empty()) return std::nullopt;
        S acc = e();
        const int i = search<true>(root(yl, yr), x_index_.bound(xs_, xl), acc, f);
        if (i < 0) return std::nullopt;
        return xs_[i];
    }
    template <class F>
    std::optional<Coord> min_left_x(const Coord& xr, const Coord& yl, const Coord& yr, F f) const {
        assert(!(yr < yl) && f(e()));
        if (empty()) return std::nullopt;
        S acc = e();
        const int i = search<false>(root(yl, yr), x_index_.bound(xs_, xr), acc, f);
        if (i < 0) return std::nullopt;
        return xs_[i];
    }
};

#endif // CompressedSegtree2D_HPP
