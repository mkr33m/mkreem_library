#ifndef ArgSort_HPP
#define ArgSort_HPP

#include <utility>

template <int dx = 1, int dy = 0, bool cw = false, typename T = long long>
bool argcmp(const std::pair<T, T> a, const std::pair<T, T> b) {
    static_assert(
        (dx == 0 && (dy == -1 || dy == 1)) ||
        (dy == 0 && (dx == -1 || dx == 1)),
        "basis must be one of (1,0),(0,1),(-1,0),(0,-1)"
    );

    const __int128 x1 = a.first, y1 = a.second, x2 = b.first, y2 = b.second;
    const bool zero_a = x1 == 0 && y1 == 0;
    const bool zero_b = x2 == 0 && y2 == 0;
    if (zero_a || zero_b) {
        return zero_a && !zero_b;
    }
    auto second_half = [](__int128 x, __int128 y) {
        __int128 along = dx * x + dy * y;
        __int128 across = dx * y - dy * x;
        return (cw ? across > 0 : across < 0) || (across == 0 && along < 0);
    };
    const bool half_a = second_half(x1, y1);
    const bool half_b = second_half(x2, y2);
    if (half_a != half_b) {
        return !half_a;
    }

    const __int128 cross = x1 * y2 - y1 * x2;
    return cw ? cross < 0 : cross > 0;
}

#endif // ArgSort_HPP
