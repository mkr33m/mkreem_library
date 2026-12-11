#ifndef GridRect_HPP
#define GridRect_HPP

#include <cassert>
#include <cstddef>
#include <limits>

// [top, bottom) × [left, right)
struct GridRect {
    int top = 0, bottom = 0, left = 0, right = 0;

    constexpr int height() const { return bottom - top; }
    constexpr int width() const { return right - left; }
    constexpr long long area() const { return 1LL * height() * width(); }

    constexpr bool in_bounds(int h, int w) const {
        return 0 <= top && top <= bottom && bottom <= h
            && 0 <= left && left <= right && right <= w;
    }
};

namespace grid_detail {
inline int dimension(long long n) {
    assert(0 <= n && n <= std::numeric_limits<int>::max());
    return static_cast<int>(n);
}

template<typename Rows>
int rectangular_width(const Rows& rows) {
    if (rows.empty()) return 0;
    const int w = dimension(rows.front().size());
    for (const auto& row : rows) {
        assert(row.size() == static_cast<std::size_t>(w));
        (void)row;
    }
    return w;
}
} // namespace grid_detail

#endif // GridRect_HPP
