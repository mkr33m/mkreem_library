#ifndef GridRect_HPP
#define GridRect_HPP

#include <cassert>
#include <cstddef>
#include <limits>

// [top, bottom) × [left, right)
struct GridRect {
    int top = 0, bottom = 0, left = 0, right = 0;

    // 左上・右下を (行, 列) の順で指定する。右下は範囲外。
    static constexpr GridRect from_corners(int top, int left, int bottom, int right) {
        assert(top <= bottom && left <= right);
        return {top, bottom, left, right};
    }
    // 1 始まりの閉区間。右下のマスも含む。
    static constexpr GridRect from_1based(int top, int left, int bottom, int right) {
        assert(1 <= top && top <= bottom && 1 <= left && left <= right);
        return {top - 1, bottom, left - 1, right};
    }
    static constexpr GridRect from_size(int top, int left, int h, int w) {
        assert(0 <= h && top <= std::numeric_limits<int>::max() - h);
        assert(0 <= w && left <= std::numeric_limits<int>::max() - w);
        return {top, top + h, left, left + w};
    }

    constexpr GridRect clipped(int h, int w) const;

    constexpr int height() const { return bottom - top; }
    constexpr int width() const { return right - left; }
    constexpr long long area() const { return 1LL * height() * width(); }

    constexpr bool in_bounds(int h, int w) const {
        return 0 <= top && top <= bottom && bottom <= h
            && 0 <= left && left <= right && right <= w;
    }
};

namespace grid_detail {
constexpr GridRect clip_rect(long long top, long long bottom, long long left, long long right,
                             int h, int w) {
    assert(top <= bottom && left <= right && h >= 0 && w >= 0);
    const auto clip = [](long long v, int n) { return v < 0 ? 0 : v > n ? n : static_cast<int>(v); };
    return {clip(top, h), clip(bottom, h), clip(left, w), clip(right, w)};
}

inline std::size_t padded_size(int h, int w) {
    const auto rows = static_cast<std::size_t>(h) + 1;
    const auto cols = static_cast<std::size_t>(w) + 1;
    assert(rows <= std::numeric_limits<std::size_t>::max() / cols);
    return rows * cols;
}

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

constexpr GridRect GridRect::clipped(int h, int w) const {
    return grid_detail::clip_rect(top, bottom, left, right, h, w);
}

#endif // GridRect_HPP
