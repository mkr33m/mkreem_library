#ifndef Segtree2D_HPP
#define Segtree2D_HPP

#include <algorithm>
#include <iostream>
#include <type_traits>
#include <utility>
#include <vector>
#include "../Others/detail/default_io.hpp"

#include "detail/Segtree2DBase.hpp"

// 可換モノイドの一点更新・矩形積。[top,bottom) × [left,right)。
template <typename S, auto op, auto e>
class Segtree2D {
    using Index = unsigned;
    using Nodes = segtree2d_detail::Nodes;
    Index h_, w_, stride_;
    std::vector<S> tree_;

    std::size_t row(Index i) const { return std::size_t(i - 1) * stride_; }

    void build() {
        for (Index i = h_; i < h_ * 2; ++i) {
            const auto a = row(i);
            for (Index j = w_ - 1; j; --j)
                tree_[a + j] = op(tree_[a + 2 * j], tree_[a + 2 * j + 1]);
        }
        // 葉の行で列方向の木を完成させた後は、連続する 2 行をまとめて畳み込む。
        for (Index i = h_ - 1; i; --i) {
            const auto a = row(i), b = row(2 * i);
            for (Index j = 1; j <= stride_; ++j)
                tree_[a + j] = op(tree_[b + j], tree_[b + stride_ + j]);
        }
    }

    template <bool Add>
    void update(int i, int j, S value) {
        assert(0 <= i && i < height() && 0 <= j && j < width());
        Index x = h_ + i;
        const Index y = w_ + j;
        S cell = Add ? op(tree_[row(x) + y], value) : std::move(value);
        while (true) {
            const auto a = row(x);
            // 同じ列の積が変わらなければ、これより上の行もすべて変化しない。
            if constexpr (std::is_integral_v<S>) {
                if (cell == tree_[a + y]) return;
            }
            tree_[a + y] = cell;
            S v = cell;
            for (Index k = y; k > 1; k >>= 1) {
                // add は可換性を使い、各祖先に直接作用させる。
                if constexpr (Add) v = op(tree_[a + (k >> 1)], value);
                else v = op(v, tree_[a + (k ^ 1)]);
                if constexpr (!Add && std::is_integral_v<S>) {
                    if (v == tree_[a + (k >> 1)]) break;
                }
                tree_[a + (k >> 1)] = v;
            }
            if (x == 1) break;
            if constexpr (Add) cell = op(tree_[row(x >> 1) + y], value);
            else cell = op(cell, tree_[row(x ^ 1) + y]);
            x >>= 1;
        }
    }

    // 探索では根が表す巡回順を使わず、実際の葉の順に区間を並べる。
    // [l,r) の左右から取り出して、初めて偽になる部分木だけを下る。
    template <bool Vertical, bool Reverse, class F>
    int boundary(int pos, int l, int r, F f) const {
        const Index n = Vertical ? h_ : w_, m = Vertical ? w_ : h_;
        assert(0 <= pos && Index(pos) <= n && 0 <= l && l <= r && Index(r) <= m);
        assert(f(e()));
        const int end = Reverse ? 0 : int(n);
        if (l == r || pos == end) return end;
        const Nodes strip(m, l, r);
        S acc = e();
        auto take = [&](Index k) {
            S next = acc;
            for (int i = 0; i < strip.count; ++i) {
                const auto j = strip.ids[i];
                const auto index = Vertical ? row(k) + j : row(j) + k;
                next = op(next, tree_[index]);
            }
            if (!f(next)) return false;
            acc = std::move(next);
            return true;
        };
        Index a = Reverse ? n : n + pos, b = Reverse ? n + pos : 2 * n;
        Index later[std::numeric_limits<Index>::digits];
        int count = 0;
        Index bad = 0;
        while (a < b) {
            if (a & 1) {
                if constexpr (Reverse) later[count++] = a;
                else if (!take(a)) { bad = a; break; }
                ++a;
            }
            if (b & 1) {
                --b;
                if constexpr (!Reverse) later[count++] = b;
                else if (!take(b)) { bad = b; break; }
            }
            a >>= 1;
            b >>= 1;
        }
        while (!bad && count) {
            Index k = later[--count];
            if (!take(k)) bad = k;
        }
        if (!bad) return end;
        while (bad < n) {
            bad = 2 * bad + Reverse;
            if (take(bad)) bad ^= 1;
        }
        return int(bad - n + Reverse);
    }

public:
    Segtree2D() : Segtree2D(0, 0) {}
    Segtree2D(int h, int w)
        : h_(h), w_(w), stride_(2 * w_ - 1), tree_(segtree2d_detail::capacity(h, w), e()) {}

    template <class Cell>
    Segtree2D(int h, int w, Cell cell) : Segtree2D(h, w) {
        if (empty()) return;
        for (int i = 0; i < h; ++i) {
            const auto a = row(h_ + i) + w_;
            for (int j = 0; j < w; ++j) tree_[a + j] = static_cast<S>(cell(i, j));
        }
        build();
    }

    template <class Row, class Map>
    Segtree2D(const std::vector<Row>& rows, Map map)
        : Segtree2D(grid_detail::dimension(rows.size()), grid_detail::rectangular_width(rows),
                    [&](int i, int j) { return map(rows[i][j]); }) {}

    template <class T>
    explicit Segtree2D(const std::vector<std::vector<T>>& rows)
        : Segtree2D(rows, [](const auto& x) { return x; }) {}

    template <class Board, class Map, class = decltype(std::declval<const Board&>().height())>
    Segtree2D(const Board& grid, Map map)
        : Segtree2D(grid.height(), grid.width(), [&](int i, int j) { return map(grid(i, j)); }) {}

    template <class Board, class = decltype(std::declval<const Board&>()(0, 0))>
    explicit Segtree2D(const Board& grid)
        : Segtree2D(grid.height(), grid.width(), [&](int i, int j) { return grid(i, j); }) {}

    static Segtree2D read(int h, int w, std::istream& in = std::cin) {
        return Segtree2D(h, w, [&](int, int) {
            S x{};
            if (!contest_io_detail::read_fast(in, x)) in >> x;
            assert(in);
            return x;
        });
    }

    int height() const { return int(h_); }
    int width() const { return int(w_); }
    bool empty() const { return tree_.empty(); }
    void clear() { std::fill(tree_.begin(), tree_.end(), e()); }

    S get(int i, int j) const {
        assert(0 <= i && i < height() && 0 <= j && j < width());
        return tree_[row(h_ + i) + w_ + j];
    }
    S operator()(int i, int j) const { return get(i, j); }
    void set(int i, int j, S s) { update<false>(i, j, std::move(s)); }
    void add(int i, int j, S s) { update<true>(i, j, std::move(s)); }

    S all_prod() const { return empty() ? e() : tree_[1]; }

    S prod(GridRect rect) const {
        assert(rect.in_bounds(height(), width()));
        const auto [t, b, l, r] = rect;
        if (t == b || l == r) return e();
        S acc = e();
        if (t + 1 == b || (t == 0 && b == height())) {
            const auto a = row(t + 1 == b ? h_ + t : 1);
            segtree2d_detail::for_nodes(w_, l, r, [&](Index j) { acc = op(acc, tree_[a + j]); });
        } else if (l + 1 == r || (l == 0 && r == width())) {
            const Index j = l + 1 == r ? w_ + l : 1;
            segtree2d_detail::for_nodes(h_, t, b, [&](Index i) { acc = op(acc, tree_[row(i) + j]); });
        } else {
            // 列区間の分解は全行で共有する。
            const Nodes cols(w_, l, r);
            segtree2d_detail::for_nodes(h_, t, b, [&](Index i) {
                const auto a = row(i);
                for (int k = 0; k < cols.count; ++k) acc = op(acc, tree_[a + cols.ids[k]]);
            });
        }
        return acc;
    }
    S prod(int top, int bottom, int left, int right) const {
        return prod({top, bottom, left, right});
    }
    S row_prod(int i, int left, int right) const {
        assert(0 <= i && i < height());
        return prod(i, i + 1, left, right);
    }
    S col_prod(int j, int top, int bottom) const {
        assert(0 <= j && j < width());
        return prod(top, bottom, j, j + 1);
    }
    S prefix(int bottom, int right) const { return prod(0, bottom, 0, right); }

    // f(e()) が真で、短冊を広げると真から偽へ高々 1 回変わること。
    template <class F>
    int max_right(int top, int bottom, int left, F f) const {
        return boundary<false, false>(left, top, bottom, f);
    }
    template <class F>
    int min_left(int top, int bottom, int right, F f) const {
        return boundary<false, true>(right, top, bottom, f);
    }
    template <class F>
    int max_bottom(int top, int left, int right, F f) const {
        return boundary<true, false>(top, left, right, f);
    }
    template <class F>
    int min_top(int bottom, int left, int right, F f) const {
        return boundary<true, true>(bottom, left, right, f);
    }
    template <auto f>
    int max_right(int t, int b, int l) const { return max_right(t, b, l, f); }
    template <auto f>
    int min_left(int t, int b, int r) const { return min_left(t, b, r, f); }
    template <auto f>
    int max_bottom(int t, int l, int r) const { return max_bottom(t, l, r, f); }
    template <auto f>
    int min_top(int b, int l, int r) const { return min_top(b, l, r, f); }
};

#endif // Segtree2D_HPP
