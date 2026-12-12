#ifndef DynamicRollingHash2D_HPP
#define DynamicRollingHash2D_HPP

#include "RollingHash2D.hpp"

template<class T = char, int K = 1>
class BasicDynamicRollingHash2D
    : public rolling_hash_detail::GridQueries<BasicDynamicRollingHash2D<T, K>, T, K> {
    using Q = rolling_hash_detail::GridQueries<BasicDynamicRollingHash2D<T, K>, T, K>;
    using A = rolling_hash_detail::Arithmetic<K>;
    using H = typename A::H;
    using Ctx = RollingHash2DContext<K>;
    using Rows = rolling_hash_detail::Rows<T>;
    using Q::h_;
    using Q::w_;
    using Q::ctx_;
    std::size_t stride_;
    std::vector<H> tree_;

    H weighted(int i, int j, T x) const {
        const H row = ctx_.row().powers()[h_ - 1 - i];
        const H column = ctx_.column().powers()[w_ - 1 - j];
        return A::mul(this->encode(x), A::mul(row, column));
    }
    H prefix(std::size_t r, std::size_t c) const {
        H v{};
        for (std::size_t i = r; i; i &= i - 1)
            for (std::size_t j = c; j; j &= j - 1)
                v = A::add(v, tree_[i * stride_ + j]);
        return v;
    }
    H raw(GridRect r) const {
        const H a = A::sub(prefix(r.bottom, r.right), prefix(r.top, r.right));
        const H b = A::sub(prefix(r.bottom, r.left), prefix(r.top, r.left));
        return A::sub(a, b);
    }

public:
    using Q::get;
    template<class Cell>
    BasicDynamicRollingHash2D(int h, int w, Cell cell, Ctx ctx = {})
        : Q(h, w, std::move(ctx)), stride_(static_cast<std::size_t>(w) + 1), tree_(Q::cells(h, w)) {
        ctx_.row().prepare(h);
        ctx_.column().prepare(w);
        // 各行の BIT を構築してから親行に加算する。構築は O(HW)。
        const auto rows = static_cast<std::size_t>(h);
        for (std::size_t i = 1; i <= rows; ++i) {
            auto* row = tree_.data() + i * stride_;
            for (std::size_t j = 1; j < stride_; ++j)
                row[j] = weighted(i - 1, j - 1, static_cast<T>(cell(i - 1, j - 1)));
            for (std::size_t j = 1; j < stride_; ++j) {
                const auto p = j + (j & -j);
                if (p < stride_) row[p] = A::add(row[p], row[j]);
            }
        }
        for (std::size_t i = 1; i <= rows; ++i) {
            const auto p = i + (i & -i);
            if (p > rows) continue;
            for (std::size_t j = 1; j < stride_; ++j) {
                auto& dest = tree_[p * stride_ + j];
                dest = A::add(dest, tree_[i * stride_ + j]);
            }
        }
    }
    explicit BasicDynamicRollingHash2D(const Rows& rows, Ctx ctx = {})
        : BasicDynamicRollingHash2D(grid_detail::dimension(rows.size()), grid_detail::rectangular_width(rows),
                                    [&](int i, int j) { return rows[i][j]; }, std::move(ctx)) {}
    void set(int i, int j, T x) {
        assert(0 <= i && i < h_ && 0 <= j && j < w_);
        const H delta = A::sub(weighted(i, j, x), raw({i, i + 1, j, j + 1}));
        for (std::size_t r = i + 1; r <= static_cast<std::size_t>(h_); r += r & -r)
            for (std::size_t c = j + 1; c < stride_; c += c & -c) {
                auto& v = tree_[r * stride_ + c];
                v = A::add(v, delta);
            }
    }
    H get(GridRect rect) const {
        assert(rect.in_bounds(h_, w_));
        const H row = ctx_.row().inverse_powers()[h_ - rect.bottom];
        const H column = ctx_.column().inverse_powers()[w_ - rect.right];
        return A::mul(raw(rect), A::mul(row, column));
    }
};

using DynamicRollingHash2D = BasicDynamicRollingHash2D<>;
using DoubleDynamicRollingHash2D = BasicDynamicRollingHash2D<char, 2>;

#endif // DynamicRollingHash2D_HPP
