#ifndef PrefixSum2D_HPP
#define PrefixSum2D_HPP

#include <vector>

#include "../Others/GridRect.hpp"

template<typename T>
class PrefixSum2D {
    int h_, w_;
    std::size_t stride_;
    std::vector<T> prefix_;

    std::size_t index(int i, int j) const {
        return static_cast<std::size_t>(i) * stride_ + j;
    }

public:
    template<typename CellAt>
    PrefixSum2D(int h, int w, CellAt cell)
        : h_(grid_detail::dimension(h)), w_(grid_detail::dimension(w)),
          stride_(static_cast<std::size_t>(w_) + 1),
          prefix_((static_cast<std::size_t>(h_) + 1) * stride_, T{}) {
        for (int i = 0; i < h_; ++i) {
            T row_sum{};
            for (int j = 0; j < w_; ++j) {
                row_sum = row_sum + static_cast<T>(cell(i, j));
                prefix_[index(i + 1, j + 1)] = prefix_[index(i, j + 1)] + row_sum;
            }
        }
    }

    template<typename U>
    explicit PrefixSum2D(const std::vector<std::vector<U>>& rows)
        : PrefixSum2D(grid_detail::dimension(rows.size()), grid_detail::rectangular_width(rows),
                      [&](int i, int j) { return rows[i][j]; }) {}

    int height() const { return h_; }
    int width() const { return w_; }

    T sum(GridRect rect) const {
        assert(rect.in_bounds(h_, w_));
        return (prefix_[index(rect.bottom, rect.right)] - prefix_[index(rect.top, rect.right)])
             - (prefix_[index(rect.bottom, rect.left)] - prefix_[index(rect.top, rect.left)]);
    }
    T sum(int top, int bottom, int left, int right) const {
        return sum(GridRect{top, bottom, left, right});
    }
};

template<typename T>
PrefixSum2D(const std::vector<std::vector<T>>&) -> PrefixSum2D<T>;

#endif // PrefixSum2D_HPP
