#ifndef LargestRectangle_HPP
#define LargestRectangle_HPP

#include <algorithm>
#include <vector>

#include "../Others/GridRect.hpp"

template<typename Allowed>
GridRect largest_rectangle(int h, int w, Allowed allowed) {
    assert(h >= 0 && w >= 0);
    if (h == 0 || w == 0) return {};
    std::vector<int> heights(w, 0);
    // Strictly increasing positive heights occupy at most min(h, w) slots above stack[0] = {0, 0}.
    struct Bar { int left, height; };
    std::vector<Bar> stack(static_cast<std::size_t>(std::min(h, w)) + 1);
    GridRect best;
    for (int i = 0; i < h; ++i) {
        int top = 0;
        auto append = [&](int right, int height) {
            int left = right;
            while (stack[top].height > height) {
                const auto [start, old_height] = stack[top--];
                const GridRect candidate{i + 1 - old_height, i + 1, start, right};
                if (candidate.area() > best.area()) best = candidate;
                left = start;
            }
            if (stack[top].height < height) stack[++top] = {left, height};
        };
        for (int j = 0; j < w; ++j) {
            heights[j] = allowed(i, j) ? heights[j] + 1 : 0;
            append(j, heights[j]);
        }
        // The trailing zero empties the stack without calling allowed(i, w).
        append(w, 0);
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
