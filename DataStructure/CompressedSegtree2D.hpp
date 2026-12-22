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

// 更新し得る点だけを登録する。op は可換モノイドの演算、e は単位元。
template <typename S, auto op, auto e, typename Coord = long long>
class CompressedSegtree2D {
    using Point = std::pair<Coord, Coord>;
    std::vector<Point> points_; // (x,y) 辞書順の添字が点の ID
    std::vector<Coord> xs_, ys_;
    std::vector<int> start_, rank_, left_;
    std::vector<S> tree_;

    // 異なる x の添字区間 [l,r) と、そのノードでの y の順位区間 [lo,hi)。
    // 同じ y でも x が違えば別の葉にするので、代入でも逆演算は不要。
    struct Slice {
        int l, r, lo, hi;
        unsigned node;
        std::size_t row;
        int mid() const { return l + (r - l) / 2; }
    };

    static int bound(const std::vector<Coord>& v, const Coord& x) {
        if (!(v.front() < x)) return 0;
        if (v.back() < x) return static_cast<int>(v.size());
        return static_cast<int>(std::lower_bound(v.begin(), v.end(), x) - v.begin());
    }

    Slice root(const Coord& yl, const Coord& yr) const {
        return {0, static_cast<int>(xs_.size()), bound(ys_, yl), bound(ys_, yr), 1, 0};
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
        for (int i = 0; i < size(); ++i) {
            if (i == 0 || xs_.back() < points_[i].first) {
                xs_.push_back(points_[i].first);
                start_.push_back(i);
            }
        }
        start_.push_back(size());
        std::size_t width = 1, height = 0;
        while (width < xs_.size()) { width *= 2; ++height; }
        if (n > tree_.max_size() / 2 / (height + 1))
            throw std::length_error("CompressedSegtree2D: tree too large");
        tree_.assign(2 * n * (height + 1), e());
        left_.resize(height * n + width - 1);
        std::vector<int> ids(n);
        rank_.resize(n);
        build({0, static_cast<int>(xs_.size()), 0, 0, 1, 0}, ids.data(), rank_.data(), values);
        ys_.reserve(n);
        for (int i = 0; i < size(); ++i) {
            rank_[ids[i]] = i;
            ys_.push_back(points_[ids[i]].second);
        }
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
            if (s.r - s.l == 1) return;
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
        const auto [a, b] = split(s);
        int ans = search<Forward>(Forward ? a : b, from, acc, f);
        return ans >= 0 ? ans : search<Forward>(Forward ? b : a, from, acc, f);
    }

public:
    CompressedSegtree2D() = default;

    explicit CompressedSegtree2D(std::vector<Point> coords) : points_(std::move(coords)) {
        std::sort(points_.begin(), points_.end());
        auto end = std::unique(points_.begin(), points_.end(),
                               [](const Point& a, const Point& b) { return !(a < b) && !(b < a); });
        points_.erase(end, points_.end());
        initialize({});
    }

    explicit CompressedSegtree2D(std::vector<std::tuple<Coord, Coord, S>> initial) {
        std::sort(initial.begin(), initial.end(), [](const auto& a, const auto& b) {
            return std::tie(std::get<0>(a), std::get<1>(a)) < std::tie(std::get<0>(b), std::get<1>(b));
        });
        std::vector<S> values;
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

    int id(const Coord& x, const Coord& y) const {
        const Point p{x, y};
        auto it = std::lower_bound(points_.begin(), points_.end(), p);
        return it == points_.end() || p < *it ? -1 : static_cast<int>(it - points_.begin());
    }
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
    void set(const Coord& x, const Coord& y, const S& value) { set(id(x, y), value); }
    void add(const Coord& x, const Coord& y, const S& value) { add(id(x, y), value); }

    S all_prod() const { return empty() ? e() : tree_[1]; }

    S prod(const Coord& xl, const Coord& xr, const Coord& yl, const Coord& yr) const {
        assert(!(xr < xl) && !(yr < yl));
        if (empty()) return e();
        const int l = bound(xs_, xl), r = bound(xs_, xr);
        if (l == r) return e();
        auto s = root(yl, yr);
        S acc = e();
        // 両端が同じ子にあればそこへ移り、分かれた後は左右の境界だけをたどる。
        while (s.lo != s.hi) {
            if (l == s.l && r == s.r) {
                accumulate(s, acc);
                break;
            }
            auto [a, b] = split(s);
            if (r <= a.r) s = a;
            else if (b.l <= l) s = b;
            else {
                while (a.lo != a.hi && a.l != l) {
                    auto [u, v] = split(a);
                    if (l < u.r) { accumulate(v, acc); a = u; }
                    else a = v;
                }
                accumulate(a, acc);
                while (b.lo != b.hi && b.r != r) {
                    auto [u, v] = split(b);
                    if (v.l < r) { accumulate(u, acc); b = v; }
                    else b = u;
                }
                accumulate(b, acc);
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
        const int i = search<true>(root(yl, yr), bound(xs_, xl), acc, f);
        if (i < 0) return std::nullopt;
        return xs_[i];
    }
    template <class F>
    std::optional<Coord> min_left_x(const Coord& xr, const Coord& yl, const Coord& yr, F f) const {
        assert(!(yr < yl) && f(e()));
        if (empty()) return std::nullopt;
        S acc = e();
        const int i = search<false>(root(yl, yr), bound(xs_, xr), acc, f);
        if (i < 0) return std::nullopt;
        return xs_[i];
    }
};

#endif // CompressedSegtree2D_HPP
