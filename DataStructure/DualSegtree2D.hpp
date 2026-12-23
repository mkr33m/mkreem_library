#ifndef DualSegtree2D_HPP
#define DualSegtree2D_HPP

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <limits>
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
        // 行の経路を一度だけ計算し、各列ノードで再利用する。
        struct Step { std::size_t parent, sibling; };
        Step path[std::numeric_limits<unsigned>::digits];
        int height = 0;
        for (unsigned p = x; p > 1; p >>= 1)
            path[height++] = {base_of(p >> 1), base_of(p ^ 1u)};
        const auto base = base_of(x);
        // 列の各祖先について行の根から降り、経路外の兄弟だけに累積作用を渡す。
        // 対象行の分は列の累積作用へ合流させ、同様に兄弟だけに渡す。
        S horizontal = identity;
        for (int k = segtree2d_detail::high_bit(y); k >= 0; --k) {
            const unsigned c = y >> k;
            S vertical = identity;
            int d = height;
            if constexpr (std::is_integral_v<S>) {
                while (d && tags_[path[d - 1].parent + c] == identity) --d;
            }
            while (d) {
                const auto step = path[--d];
                const auto p = step.parent + c, q = step.sibling + c;
                vertical = op(std::move(vertical), tags_[p]);
                tags_[p] = identity;
                tags_[q] = op(tags_[q], vertical);
            }
            if (!k) break;
            horizontal = op(std::move(horizontal), op(std::move(vertical), tags_[base + c]));
            tags_[base + c] = identity;
            if constexpr (std::is_integral_v<S>) {
                if (horizontal == identity) continue;
            }
            const auto sibling = base + ((y >> (k - 1)) ^ 1u);
            tags_[sibling] = op(tags_[sibling], horizontal);
        }
        tags_[base + y] = std::move(value);
    }

    // 列ノードを番号順に処理。内部節点の累積値は出力に置き、葉で順に上書きする。
    // 葉 w+j の親は j 以上なので、その累積値は読み出し時にまだ残っている。
    std::vector<std::vector<S>> materialize() const {
        std::vector<std::vector<S>> out(h_);
        if (empty()) return out;
        const unsigned h = h_, w = w_;
        const S identity = e();
        // 行の経路上で保持する列数を制限し、作業領域を O(log H) に抑える。
        const std::size_t block = std::min<std::size_t>(stride_, 2048);
        std::vector<S> path(block * (segtree2d_detail::high_bit(2 * h - 1) + 1), identity);
        for (std::size_t first = 1; first <= stride_; first += block) {
            const std::size_t last = std::min(first + block, stride_ + 1);
            auto visit = [&](auto&& self, unsigned row, std::size_t offset) -> void {
                const auto base = base_of(row);
                if (row < h) {
                    for (std::size_t c = first; c < last; ++c)
                        path[offset + block + (c - first)] = op(path[offset + (c - first)], tags_[base + c]);
                    self(self, 2 * row, offset + block);
                    self(self, 2 * row + 1, offset + block);
                } else {
                    auto& dest = out[row - h];
                    if (first == 1) dest.assign(w, identity);
                    // 兄弟 2 点で列の親の読み出しを共有する。両端の片方だけの点も処理する。
                    auto expand = [&](std::size_t l, std::size_t r, std::size_t shift) {
                        if (l >= r) return;
                        auto write = [&](std::size_t c, const S& prefix) {
                            dest[c - shift] = op(prefix, op(path[offset + (c - first)], tags_[base + c]));
                        };
                        if (l & 1) {
                            write(l, dest[l / 2]);
                            ++l;
                        }
                        for (; l + 1 < r; l += 2) {
                            const S prefix = dest[l / 2];
                            write(l, prefix);
                            write(l + 1, prefix);
                        }
                        if (l < r) write(l, dest[l / 2]);
                    };
                    expand(first, std::min<std::size_t>(last, w), 0);
                    expand(std::max<std::size_t>(first, w), last, w);
                }
            };
            visit(visit, 1, 0);
        }
        return out;
    }
};

#endif // DualSegtree2D_HPP
