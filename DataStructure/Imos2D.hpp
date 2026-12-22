#ifndef Imos2D_HPP
#define Imos2D_HPP

#include <algorithm>
#include <utility>
#include <vector>

#include "PrefixSum2D.hpp"

template<typename T = long long>
class Imos2D {
    int h_, w_;
    std::size_t stride_;
    std::vector<T> diff_;

    std::size_t index(int i, int j) const {
        return static_cast<std::size_t>(i) * stride_ + j;
    }

    // 行優先に 1 回ずつ読むときだけ使う。列ごとに直前の行の値を保持する。
    auto reader() const {
        return [this, above = std::vector<T>(h_ ? w_ : 0, T{}), row = T{}]
               (int i, int j) mutable -> T {
            if (j == 0) row = T{};
            row = row + diff_[index(i, j)];
            above[j] = above[j] + row;
            return above[j];
        };
    }

    // 出力先があるときは直前の行をそのまま利用する。
    template<typename RowAt>
    void write_rows(RowAt row_at) const {
        if (!h_ || !w_) return;
        auto above = row_at(0);
        for (int i = 0; i < h_; ++i) {
            const auto src = diff_.begin() + index(i, 0);
            const auto out = i == 0 ? above : row_at(i);
            T row{};
            for (int j = 0; j < w_; ++j) {
                row = row + src[j];
                out[j] = i == 0 ? row : above[j] + row;
            }
            above = out;
        }
    }

public:
    Imos2D(int h, int w)
        : h_(grid_detail::dimension(h)), w_(grid_detail::dimension(w)),
          stride_(static_cast<std::size_t>(w_) + 1),
          diff_(grid_detail::padded_size(h_, w_), T{}) {}

    int height() const { return h_; }
    int width() const { return w_; }

    void clear() { std::fill(diff_.begin(), diff_.end(), T{}); }

    void add(GridRect rect, const T& value = T{1}) {
        assert(rect.in_bounds(h_, w_));
        if (rect.top == rect.bottom || rect.left == rect.right) return;
        const auto top = index(rect.top, 0), bottom = index(rect.bottom, 0);
        diff_[top + rect.left] = diff_[top + rect.left] + value;
        diff_[top + rect.right] = diff_[top + rect.right] - value;
        diff_[bottom + rect.left] = diff_[bottom + rect.left] - value;
        diff_[bottom + rect.right] = diff_[bottom + rect.right] + value;
    }
    void add(int top, int bottom, int left, int right, const T& value = T{1}) {
        add(GridRect{top, bottom, left, right}, value);
    }
    void add_point(int i, int j, const T& value = T{1}) {
        assert(0 <= i && i < h_ && 0 <= j && j < w_);
        add(i, i + 1, j, j + 1, value);
    }
    void add_clipped(GridRect rect, const T& value = T{1}) {
        add(rect.clipped(h_, w_), value);
    }
    void add_clipped(long long top, long long bottom, long long left, long long right,
                     const T& value = T{1}) {
        add(grid_detail::clip_rect(top, bottom, left, right, h_, w_), value);
    }

    std::vector<std::vector<T>> build() const {
        std::vector<std::vector<T>> result(h_);
        write_rows([&](int i) {
            result[i].resize(w_);
            return result[i].begin();
        });
        return result;
    }

    std::vector<T> build_flat() const & {
        std::vector<T> result(static_cast<std::size_t>(h_) * w_);
        write_rows([&](int i) { return result.begin() + static_cast<std::size_t>(i) * w_; });
        return result;
    }
    // 出力位置は読み取り位置を越えないので、差分配列自身へ書き込める。
    std::vector<T> build_flat() && {
        write_rows([&](int i) { return diff_.begin() + static_cast<std::size_t>(i) * w_; });
        diff_.resize(static_cast<std::size_t>(h_) * w_);
        h_ = w_ = 0;
        stride_ = 1;
        return std::move(diff_);
    }

    template<typename F>
    void for_each_cell(F&& f) const {
        if (!h_ || !w_) return;
        auto cell = reader();
        for (int i = 0; i < h_; ++i) {
            for (int j = 0; j < w_; ++j) f(i, j, cell(i, j));
        }
    }

    template<typename U = T>
    PrefixSum2D<U> to_prefix() const {
        return PrefixSum2D<U>(h_, w_, reader());
    }
    template<typename U = T, typename Map>
    PrefixSum2D<U> to_prefix(Map&& map) const {
        auto cell = reader();
        return PrefixSum2D<U>(h_, w_, [&](int i, int j) { return map(cell(i, j)); });
    }
};

#endif // Imos2D_HPP
