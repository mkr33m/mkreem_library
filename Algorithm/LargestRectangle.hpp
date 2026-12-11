#ifndef LargestRectangle_HPP
#define LargestRectangle_HPP

#include <utility>
#include <vector>

#include "../Others/GridRect.hpp"

template<typename Allowed>
GridRect largest_rectangle(int h, int w, Allowed allowed) {
    assert(h >= 0 && w >= 0);
    if (h == 0 || w == 0) return {};
    std::vector<int> heights(static_cast<std::size_t>(w) + 1, 0);
    std::vector<std::pair<int, int>> stack;
    stack.reserve(w);
    GridRect best;
    for (int i = 0; i < h; ++i) {
        for (int j = 0; j < w; ++j) heights[j] = allowed(i, j) ? heights[j] + 1 : 0;
        stack.clear();
        // The trailing zero closes any remaining intervals.
        for (std::size_t j = 0; j < heights.size(); ++j) {
            const int right = static_cast<int>(j);
            const int height = heights[j];
            int left = right;
            while (!stack.empty() && stack.back().second > height) {
                const auto [start, old_height] = stack.back();
                stack.pop_back();
                const GridRect candidate{i + 1 - old_height, i + 1, start, right};
                if (candidate.area() > best.area()) best = candidate;
                left = start;
            }
            if (height > 0 && (stack.empty() || stack.back().second < height)) {
                stack.emplace_back(left, height);
            }
        }
    }
    return best;
}

template<typename Rows, typename Predicate>
GridRect largest_rectangle(const Rows& rows, Predicate allowed) {
    return largest_rectangle(grid_detail::dimension(rows.size()), grid_detail::rectangular_width(rows),
                             [&](int i, int j) { return allowed(rows[i][j]); });
}

template<typename Rows>
GridRect largest_rectangle(const Rows& rows) {
    return largest_rectangle(rows, [](const auto& cell) { return static_cast<bool>(cell); });
}

#endif // LargestRectangle_HPP
