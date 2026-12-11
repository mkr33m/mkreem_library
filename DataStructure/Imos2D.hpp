#ifndef Imos2D_HPP
#define Imos2D_HPP

#include <vector>

#include "../Others/GridRect.hpp"

template<typename T>
class Imos2D {
    int h_, w_;
    std::size_t stride_;
    std::vector<T> diff_;

    std::size_t index(int i, int j) const {
        return static_cast<std::size_t>(i) * stride_ + j;
    }

public:
    Imos2D(int h, int w)
        : h_(grid_detail::dimension(h)), w_(grid_detail::dimension(w)),
          stride_(static_cast<std::size_t>(w_) + 1),
          diff_((static_cast<std::size_t>(h_) + 1) * stride_, T{}) {}

    int height() const { return h_; }
    int width() const { return w_; }

    void add(GridRect rect, const T& value) {
        assert(rect.in_bounds(h_, w_));
        if (rect.area() == 0) return;
        const auto tl = index(rect.top, rect.left);
        const auto tr = index(rect.top, rect.right);
        const auto bl = index(rect.bottom, rect.left);
        const auto br = index(rect.bottom, rect.right);
        diff_[tl] = diff_[tl] + value;
        diff_[tr] = diff_[tr] - value;
        diff_[bl] = diff_[bl] - value;
        diff_[br] = diff_[br] + value;
    }
    void add(int top, int bottom, int left, int right, const T& value) {
        add(GridRect{top, bottom, left, right}, value);
    }

    std::vector<std::vector<T>> build() const {
        std::vector<std::vector<T>> result(h_);
        if (h_ == 0 || w_ == 0) return result;
        std::vector<T> column_sum(w_, T{});
        for (int i = 0; i < h_; ++i) {
            result[i].reserve(w_);
            T row_sum{};
            for (int j = 0; j < w_; ++j) {
                row_sum = row_sum + diff_[index(i, j)];
                column_sum[j] = column_sum[j] + row_sum;
                result[i].push_back(column_sum[j]);
            }
        }
        return result;
    }
};

#endif // Imos2D_HPP
