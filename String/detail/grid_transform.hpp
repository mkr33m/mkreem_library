#ifndef mkreem_grid_transform_HPP
#define mkreem_grid_transform_HPP

#include <array>
#include <cassert>
#include <utility>

namespace grid_detail {
inline int wrap_index(long long index, int length) {
    if (length == 0) return 0;
    const int rem = static_cast<int>(index % length);
    return rem < 0 ? rem + length : rem;
}

// Each current axis is a signed original axis followed by a cyclic translation.
class Transform {
    struct Axis {
        int source;
        int sign = 1;
        int origin = 0;
        int shift = 0; // Only the translation contributed by shift().
    };

    int lengths[2];
    Axis axes[2] = {Axis{0}, Axis{1}};

public:
    Transform(int h = 0, int w = 0) : lengths{h, w} {}

    int height() const { return lengths[0]; }
    int width() const { return lengths[1]; }
    int offset_i() const { return axes[0].shift; }
    int offset_j() const { return axes[1].shift; }

    void transpose() {
        std::swap(lengths[0], lengths[1]);
        std::swap(axes[0], axes[1]);
    }

    void flip(int a) {
        Axis& axis = axes[a];
        axis.sign = -axis.sign;
        axis.origin = lengths[a] == 0 ? 0 : lengths[a] - 1 - axis.origin;
        axis.shift = wrap_index(-axis.shift, lengths[a]);
    }

    void shift(long long di, long long dj) {
        if (height() == 0 || width() == 0) return;
        const long long delta[2] = {di, dj};
        for (int a = 0; a < 2; ++a) {
            const int d = wrap_index(delta[a], lengths[a]);
            axes[a].origin = wrap_index(1LL * axes[a].origin + d, lengths[a]);
            axes[a].shift = wrap_index(1LL * axes[a].shift + d, lengths[a]);
        }
    }

    std::pair<int, int> original_to_current(int i, int j) const {
        const int original[] = {i, j};
        std::array<int, 2> current{};
        for (int a = 0; a < 2; ++a) {
            const Axis& axis = axes[a];
            const int coordinate = original[axis.source];
            assert(0 <= coordinate && coordinate < lengths[a]);
            current[a] = wrap_index(1LL * axis.sign * coordinate + axis.origin, lengths[a]);
        }
        return {current[0], current[1]};
    }

    std::pair<int, int> current_to_original(int i, int j) const {
        const int current[] = {i, j};
        std::array<int, 2> original{};
        for (int a = 0; a < 2; ++a) {
            const Axis& axis = axes[a];
            assert(0 <= current[a] && current[a] < lengths[a]);
            original[axis.source] = wrap_index(axis.sign * (1LL * current[a] - axis.origin), lengths[a]);
        }
        return {original[0], original[1]};
    }
};

template<typename GridType>
void rotate(GridType& grid, int quarter_turns) {
    switch (wrap_index(quarter_turns, 4)) {
        case 1: grid.rotate90(); break;
        case 2: grid.rotate180(); break;
        case 3: grid.rotate270(); break;
    }
}
} // namespace grid_detail

#endif // mkreem_grid_transform_HPP
