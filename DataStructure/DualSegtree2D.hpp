#ifndef DualSegtree2D_HPP
#define DualSegtree2D_HPP

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <type_traits>
#include <utility>
#include <vector>

#include "detail/Segtree2DBase.hpp"

// 可換モノイド。各ノードに、その長方形全体へ適用した値を持たせる。
template <typename S, auto op, auto e>
class DualSegtree2D {
    int h_, w_;
    std::size_t stride_;
    std::vector<S> tags_;

    std::size_t base_of(unsigned row) const { return (row - 1) * stride_; }

    void push(std::size_t p, std::size_t a, std::size_t b, const S& identity) {
        if constexpr (std::is_integral_v<S>) {
            if (tags_[p] == identity) return;
        }
        tags_[a] = op(tags_[a], tags_[p]);
        tags_[b] = op(tags_[b], tags_[p]);
        tags_[p] = identity;
    }

public:
    DualSegtree2D() : DualSegtree2D(0, 0) {}
    DualSegtree2D(int h, int w)
        : h_(h), w_(w), stride_(2u * w - 1), tags_(segtree2d_detail::capacity(h, w), e()) {}

    template <typename CellAt>
    DualSegtree2D(int h, int w, CellAt cell) : DualSegtree2D(h, w) {
        if (empty()) return;
        for (int i = 0; i < h_; ++i) {
            const auto base = base_of(static_cast<unsigned>(h_) + i) + w_;
            for (int j = 0; j < w_; ++j) tags_[base + j] = static_cast<S>(cell(i, j));
        }
    }
    template <typename Row, typename Map>
    DualSegtree2D(const std::vector<Row>& rows, Map map)
        : DualSegtree2D(grid_detail::dimension(rows.size()), grid_detail::rectangular_width(rows),
                        [&](int i, int j) { return map(rows[i][j]); }) {}
    template <typename T>
    explicit DualSegtree2D(const std::vector<std::vector<T>>& rows)
        : DualSegtree2D(rows, [](const T& x) { return x; }) {}

    int height() const { return h_; }
    int width() const { return w_; }
    bool empty() const { return h_ == 0 || w_ == 0; }
    void clear() { std::fill(tags_.begin(), tags_.end(), e()); }

    void apply(GridRect rect, const S& value) {
        assert(rect.in_bounds(h_, w_));
        if (!rect.height() || !rect.width()) return;
        if (rect.width() == w_ || rect.width() == 1) {
            const unsigned col = rect.width() == w_ ? 1u : static_cast<unsigned>(w_) + rect.left;
            segtree2d_detail::for_nodes(h_, rect.top, rect.bottom, [&](unsigned row) {
                const auto p = base_of(row) + col;
                tags_[p] = op(tags_[p], value);
            });
            return;
        }
        // 複数の行ノードで列区間の分解を共有する。
        const segtree2d_detail::Nodes cols(w_, rect.left, rect.right);
        segtree2d_detail::for_nodes(h_, rect.top, rect.bottom, [&](unsigned row) {
            const auto base = base_of(row);
            for (int k = 0; k < cols.count; ++k) {
                const auto p = base + cols.ids[k];
                tags_[p] = op(tags_[p], value);
            }
        });
    }
    void apply(int top, int bottom, int left, int right, const S& value) {
        apply({top, bottom, left, right}, value);
    }
    void apply(int i, int j, const S& value) {
        assert(0 <= i && i < h_ && 0 <= j && j < w_);
        const auto p = base_of(static_cast<unsigned>(h_) + i) + w_ + j;
        tags_[p] = op(tags_[p], value);
    }

    S get(int i, int j) const {
        assert(0 <= i && i < h_ && 0 <= j && j < w_);
        const unsigned leaf = static_cast<unsigned>(w_) + j;
        S result = e();
        for (unsigned x = static_cast<unsigned>(h_) + i; x; x >>= 1) {
            const auto base = base_of(x);
            for (unsigned y = leaf; y; y >>= 1) result = op(std::move(result), tags_[base + y]);
        }
        return result;
    }
    S operator()(int i, int j) const { return get(i, j); }

    void set(int i, int j, S value) {
        assert(0 <= i && i < h_ && 0 <= j && j < w_);
        const unsigned x = static_cast<unsigned>(h_) + i, y = static_cast<unsigned>(w_) + j;
        const S identity = e();
        // この点を含むタグだけ、まず行の葉へ、次にその行で列の葉へ降ろす。
        for (int k = segtree2d_detail::high_bit(x); k > 0; --k) {
            const auto p = base_of(x >> k), child = base_of(2 * (x >> k));
            for (unsigned c = y; c; c >>= 1) push(p + c, child + c, child + stride_ + c, identity);
        }
        const auto base = base_of(x);
        for (int k = segtree2d_detail::high_bit(y); k > 0; --k) {
            const unsigned c = y >> k;
            push(base + c, base + 2 * c, base + 2 * c + 1, identity);
        }
        tags_[base + y] = std::move(value);
    }

    // 行の根から現在のノードまでの累積値だけを作業領域に残し、葉で列方向を展開する。
    std::vector<std::vector<S>> materialize() const {
        std::vector<std::vector<S>> out(h_);
        if (empty()) return out;
        const unsigned h = h_;
        std::vector<S> path(stride_ * (segtree2d_detail::high_bit(2 * h - 1) + 1) + 1, e());
        auto visit = [&](auto&& self, unsigned row, std::size_t offset) -> void {
            const auto base = base_of(row);
            if (row == 1) {
                std::copy_n(tags_.begin() + base + 1, stride_, path.begin() + 1);
            } else {
                for (std::size_t c = 1; c <= stride_; ++c)
                    path[offset + c] = op(path[offset - stride_ + c], tags_[base + c]);
            }
            if (row < h) {
                self(self, 2 * row, offset + stride_);
                self(self, 2 * row + 1, offset + stride_);
            } else {
                for (std::size_t c = 2; c <= stride_; ++c)
                    path[offset + c] = op(path[offset + c / 2], path[offset + c]);
                out[row - h].assign(path.begin() + offset + w_, path.begin() + offset + stride_ + 1);
            }
        };
        visit(visit, 1, 0);
        return out;
    }
};

#endif // DualSegtree2D_HPP
