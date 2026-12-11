#ifndef LargestSquare_HPP
#define LargestSquare_HPP

#include <algorithm>
#include <vector>

#include "../Others/GridRect.hpp"

template<typename Allowed>
GridRect largest_square(int h, int w, Allowed allowed) {
    assert(h >= 0 && w >= 0);
    if (h == 0 || w == 0) return {};
    std::vector<int> sides(static_cast<std::size_t>(w) + 1, 0);
    GridRect best;
    for (int i = 0; i < h; ++i) {
        int upper_left = 0;
        for (int j = 0; j < w; ++j) {
            const int above = sides[j + 1];
            const int side = allowed(i, j) ? 1 + std::min({sides[j], above, upper_left}) : 0;
            upper_left = above;
            sides[j + 1] = side;
            if (side > best.height()) best = {i + 1 - side, i + 1, j + 1 - side, j + 1};
        }
    }
    return best;
}

template<typename Rows, typename Predicate>
GridRect largest_square(const Rows& rows, Predicate allowed) {
    return largest_square(grid_detail::dimension(rows.size()), grid_detail::rectangular_width(rows),
                          [&](int i, int j) { return allowed(rows[i][j]); });
}

template<typename Rows>
GridRect largest_square(const Rows& rows) {
    return largest_square(rows, [](const auto& cell) { return static_cast<bool>(cell); });
}

#endif // LargestSquare_HPP
