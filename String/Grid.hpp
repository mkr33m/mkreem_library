#ifndef Grid_HPP
#define Grid_HPP

#include <algorithm>
#include <array>
#include <cassert>
#include <cstdlib>
#include <initializer_list>
#include <iostream>
#include <iterator>
#include <optional>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

#include "../Others/GridRect.hpp"
#include "detail/grid_transform.hpp"

template<typename T> class LazyGrid;

template<typename T>
class Grid {
public:
    using Coord = std::pair<int, int>;
    using Row = std::vector<T>;
    using reference = typename Row::reference;
    using const_reference = typename Row::const_reference;

    inline static constexpr std::array<Coord, 4> dirs4 = {
        Coord{-1, 0}, Coord{1, 0}, Coord{0, -1}, Coord{0, 1}
    };
    inline static constexpr std::array<Coord, 8> dirs8 = {
        Coord{-1, 0}, Coord{1, 0}, Coord{0, -1}, Coord{0, 1},
        Coord{-1, -1}, Coord{-1, 1}, Coord{1, -1}, Coord{1, 1}
    };

    template<std::size_t N>
    class Neighbors {
        std::array<Coord, N> cells{};
        std::size_t count = 0;
        friend class Grid<T>;

    public:
        auto begin() const { return cells.begin(); }
        auto end() const { return cells.begin() + count; }
        std::size_t size() const { return count; }
        bool empty() const { return count == 0; }
        Coord operator[](std::size_t index) const {
            assert(index < count);
            return cells[index];
        }
    };

private:
    std::vector<Row> grid_;
    grid_detail::Transform transform_;
    friend class LazyGrid<T>;

    using Iterator = typename Row::iterator;
    static constexpr bool can_move_cells = std::is_move_constructible_v<T> && std::is_move_assignable_v<T>;

    static void swap_cells(Iterator a, Iterator b) {
        if constexpr (can_move_cells) {
            std::iter_swap(a, b);
        } else {
            // Keep supporting copy-only cells in the original transformation API.
            const T value = *a;
            *a = *b;
            *b = value;
        }
    }
    static void reverse_cells(Iterator first, Iterator last) {
        if constexpr (can_move_cells) {
            std::reverse(first, last);
        } else {
            while (last - first > 1) {
                --last;
                swap_cells(first, last);
                ++first;
            }
        }
    }

    template<typename Directions, typename Emit>
    void for_neighbors(int i, int j, const Directions& dirs, Emit emit) const {
        assert(in_bounds(i, j));
        for (const auto& dir : dirs) {
            const auto [ni, nj] = move(i, j, dir);
            if (in_bounds(ni, nj)) emit(Coord{static_cast<int>(ni), static_cast<int>(nj)});
        }
    }

    template<typename Predicate>
    std::optional<GridRect> box_if(Predicate matches) const {
        GridRect box{height(), 0, width(), 0};
        for (int i = 0; i < height(); ++i) {
            for (int j = 0; j < width(); ++j) {
                if (matches(grid_[i][j])) {
                    box.top = std::min(box.top, i);
                    box.bottom = i + 1;
                    box.left = std::min(box.left, j);
                    box.right = std::max(box.right, j + 1);
                }
            }
        }
        if (box.bottom == 0) return std::nullopt;
        return box;
    }

public:
    Grid() = default;

    Grid(int h, int w, const T& value = T{})
        : grid_(grid_detail::dimension(h)), transform_(h, grid_detail::dimension(w)) {
        for (auto& row : grid_) row.assign(w, value);
    }

    Grid(const std::vector<Row>& rows)
        : grid_(rows), transform_(grid_detail::dimension(rows.size()), grid_detail::rectangular_width(rows)) {}

    Grid(std::initializer_list<Row> rows) : Grid(std::vector<Row>(rows)) {}

    Grid(std::vector<std::string> rows, char padding = ' ') {
        std::size_t w = 0;
        for (const auto& row : rows) w = std::max(w, row.size());
        transform_ = grid_detail::Transform(grid_detail::dimension(rows.size()), grid_detail::dimension(w));
        grid_.resize(rows.size());
        for (std::size_t i = 0; i < rows.size(); ++i) {
            grid_[i].resize(w);
            std::copy(rows[i].begin(), rows[i].end(), grid_[i].begin());
            std::fill(grid_[i].begin() + rows[i].size(), grid_[i].end(), padding);
        }
    }

    Grid(std::initializer_list<const char*> rows, char padding = ' ')
        : Grid(std::vector<std::string>(rows.begin(), rows.end()), padding) {}

    int height() const { return transform_.height(); }
    int width() const { return transform_.width(); }
    std::size_t get_H() const { return height(); }
    std::size_t get_W() const { return width(); }
    std::size_t size() const { return get_H() * get_W(); }
    bool empty() const { return height() == 0 || width() == 0; }

    bool in_bounds(long long i, long long j) const {
        return 0 <= i && i < height() && 0 <= j && j < width();
    }

    reference operator()(int i, int j) {
        assert(in_bounds(i, j));
        return grid_[i][j];
    }
    const_reference operator()(int i, int j) const {
        assert(in_bounds(i, j));
        return grid_[i][j];
    }

    T get(int i, int j) const { return (*this)(i, j); }
    void set(int i, int j, T value) { (*this)(i, j) = value; }
    const std::vector<Row>& get_data() const { return grid_; }

    void fill(const T& value) {
        for (auto& row : grid_) std::fill(row.begin(), row.end(), value);
    }

    std::size_t id(int i, int j) const {
        assert(in_bounds(i, j));
        return static_cast<std::size_t>(i) * get_W() + j;
    }
    Coord position(std::size_t index) const {
        assert(index < size());
        return {static_cast<int>(index / get_W()), static_cast<int>(index % get_W())};
    }

    std::istream& read(std::istream& in = std::cin) {
        for (auto& row : grid_) {
            for (int j = 0; j < width(); ++j) {
                T value{};
                if (!(in >> value)) return in;
                row[j] = value;
            }
        }
        return in;
    }

    std::ostream& write(std::ostream& out, bool space = false) const {
        for (const auto& row : grid_) {
            for (int j = 0; j < width(); ++j) {
                if (space && j > 0) out << ' ';
                out << row[j];
            }
            out << '\n';
        }
        return out;
    }
    void print(bool space = false) const { write(std::cout, space); }

    std::vector<std::string> to_strings() const {
        std::vector<std::string> rows;
        rows.reserve(get_H());
        for (const auto& row : grid_) rows.emplace_back(row.begin(), row.end());
        return rows;
    }

    static std::pair<long long, long long> move(int i, int j, Coord dir) {
        return {1LL * i + dir.first, 1LL * j + dir.second};
    }
    Coord wrap(long long i, long long j) const {
        return {grid_detail::wrap_index(i, height()), grid_detail::wrap_index(j, width())};
    }
    static long long manhattan_distance(Coord a, Coord b) {
        return std::abs(1LL * a.first - b.first) + std::abs(1LL * a.second - b.second);
    }
    static long long chebyshev_distance(Coord a, Coord b) {
        return std::max(std::abs(1LL * a.first - b.first), std::abs(1LL * a.second - b.second));
    }

    template<std::size_t N>
    Neighbors<N> neighbors(int i, int j, const std::array<Coord, N>& dirs) const {
        Neighbors<N> result;
        for_neighbors(i, j, dirs, [&](Coord cell) { result.cells[result.count++] = cell; });
        return result;
    }
    template<typename Directions>
    std::vector<Coord> neighbors(int i, int j, const Directions& dirs) const {
        std::vector<Coord> result;
        for_neighbors(i, j, dirs, [&](Coord cell) { result.push_back(cell); });
        return result;
    }
    std::vector<Coord> neighbors(int i, int j, std::initializer_list<Coord> dirs) const {
        return neighbors<std::initializer_list<Coord>>(i, j, dirs);
    }
    Neighbors<4> neighbors4(int i, int j) const { return neighbors(i, j, dirs4); }
    Neighbors<8> neighbors8(int i, int j) const { return neighbors(i, j, dirs8); }

    Coord original_to_current(int i, int j) const { return transform_.original_to_current(i, j); }
    Coord current_to_original(int i, int j) const { return transform_.current_to_original(i, j); }
    int offset_i() const { return transform_.offset_i(); }
    int offset_j() const { return transform_.offset_j(); }

    void transpose() {
        const int h = height(), w = width();
        if (h == w) {
            for (int i = 0; i < h; ++i) {
                for (int j = i + 1; j < w; ++j) {
                    swap_cells(grid_[i].begin() + j, grid_[j].begin() + i);
                }
            }
        } else {
            Grid result(w, h);
            for (int i = 0; i < h; ++i) {
                for (int j = 0; j < w; ++j) result.grid_[j][i] = grid_[i][j];
            }
            grid_.swap(result.grid_);
        }
        transform_.transpose();
    }
    void left_right_flip() {
        for (auto& row : grid_) reverse_cells(row.begin(), row.end());
        transform_.flip(1);
    }
    void upside_down() {
        std::reverse(grid_.begin(), grid_.end());
        transform_.flip(0);
    }
    void rotate90() {
        transpose();
        upside_down();
    }
    void rotate180() {
        upside_down();
        left_right_flip();
    }
    void rotate270() {
        transpose();
        left_right_flip();
    }
    void rotate(int quarter_turns = 1) { grid_detail::rotate(*this, quarter_turns); }
    void rotate_ccw() { rotate90(); }
    void rotate_cw() { rotate270(); }
    void flip_horizontal() { left_right_flip(); }
    void flip_vertical() { upside_down(); }

    void shift(long long di, long long dj) {
        if (empty()) return;
        const auto [down, right] = wrap(di, dj);
        if (down != 0) std::rotate(grid_.begin(), grid_.end() - down, grid_.end());
        if (right != 0) {
            for (auto& row : grid_) {
                if constexpr (can_move_cells) {
                    std::rotate(row.begin(), row.end() - right, row.end());
                } else {
                    reverse_cells(row.begin(), row.end() - right);
                    reverse_cells(row.end() - right, row.end());
                    reverse_cells(row.begin(), row.end());
                }
            }
        }
        transform_.shift(down, right);
    }
    void parallel_shift(int di, int dj) { shift(di, dj); }

    Grid subgrid(GridRect rect) const {
        assert(rect.in_bounds(height(), width()));
        Grid result(rect.height(), rect.width());
        for (int i = rect.top; i < rect.bottom; ++i) {
            std::copy(grid_[i].begin() + rect.left, grid_[i].begin() + rect.right,
                      result.grid_[i - rect.top].begin());
        }
        return result;
    }
    Grid subgrid(int top, int bottom, int left, int right) const {
        return subgrid(GridRect{top, bottom, left, right});
    }
    const Row& row(int i) const {
        assert(0 <= i && i < height());
        return grid_[i];
    }
    Row column(int j) const {
        assert(0 <= j && j < width());
        Row result;
        result.reserve(get_H());
        for (const auto& row : grid_) result.push_back(row[j]);
        return result;
    }
    Grid pad(int top, int bottom, int left, int right, const T& value = T{}) const {
        assert(top >= 0 && bottom >= 0 && left >= 0 && right >= 0);
        Grid result(grid_detail::dimension(1LL * height() + top + bottom),
                    grid_detail::dimension(1LL * width() + left + right), value);
        for (int i = 0; i < height(); ++i) {
            std::copy(grid_[i].begin(), grid_[i].end(), result.grid_[i + top].begin() + left);
        }
        return result;
    }
    std::optional<GridRect> bounding_box(const T& value) const {
        return box_if([&](const T& cell) { return cell == value; });
    }
    Grid trimmed(const T& background) const {
        const auto box = box_if([&](const T& cell) { return !(cell == background); });
        return box ? subgrid(*box) : Grid{};
    }
    void trim(const T& background) { *this = trimmed(background); }

    std::optional<Coord> find(const T& value) const {
        for (int i = 0; i < height(); ++i) {
            const auto it = std::find(grid_[i].begin(), grid_[i].end(), value);
            if (it != grid_[i].end()) return Coord{i, static_cast<int>(it - grid_[i].begin())};
        }
        return std::nullopt;
    }
    std::vector<Coord> find_all(const T& value) const {
        std::vector<Coord> cells;
        for (int i = 0; i < height(); ++i) {
            for (int j = 0; j < width(); ++j) {
                if (grid_[i][j] == value) cells.emplace_back(i, j);
            }
        }
        return cells;
    }
    std::size_t count(const T& value) const {
        std::size_t result = 0;
        for (const auto& row : grid_) result += std::count(row.begin(), row.end(), value);
        return result;
    }
    void replace(T from, T to) {
        for (auto& row : grid_) std::replace(row.begin(), row.end(), from, to);
    }

    bool operator==(const Grid& other) const {
        return height() == other.height() && width() == other.width() && grid_ == other.grid_;
    }
    bool operator!=(const Grid& other) const { return !(*this == other); }
    bool operator<(const Grid& other) const {
        if (height() != other.height()) return height() < other.height();
        if (width() != other.width()) return width() < other.width();
        return grid_ < other.grid_;
    }

    Grid rotated(int quarter_turns = 1) const {
        Grid result = *this;
        result.rotate(quarter_turns);
        return result;
    }
    Grid transposed() const {
        Grid result = *this;
        result.transpose();
        return result;
    }
    Grid flipped_horizontal() const {
        Grid result = *this;
        result.flip_horizontal();
        return result;
    }
    Grid flipped_vertical() const {
        Grid result = *this;
        result.flip_vertical();
        return result;
    }
    Grid shifted(long long di, long long dj) const {
        Grid result = *this;
        result.shift(di, dj);
        return result;
    }

    std::array<Grid, 4> rotations() const {
        return {*this, rotated(1), rotated(2), rotated(3)};
    }
    std::array<Grid, 8> symmetries() const {
        const Grid reflected = flipped_horizontal();
        return {*this, rotated(1), rotated(2), rotated(3),
                reflected, reflected.rotated(1), reflected.rotated(2), reflected.rotated(3)};
    }
    std::vector<Grid> unique_symmetries() const {
        std::vector<Grid> result;
        for (auto& grid : symmetries()) {
            if (std::find(result.begin(), result.end(), grid) == result.end()) result.push_back(std::move(grid));
        }
        return result;
    }
    bool is_rotation_equal(const Grid& other) const {
        if (*this == other) return true;
        if (height() != other.height() || width() != other.width()) {
            if (height() != other.width() || width() != other.height()) return false;
        }
        Grid candidate = *this;
        for (int k = 1; k < 4; ++k) {
            candidate.rotate90();
            if (candidate == other) return true;
        }
        return false;
    }
    bool is_symmetry_equal(const Grid& other) const {
        return is_rotation_equal(other) || flipped_horizontal().is_rotation_equal(other);
    }
    Grid canonical() const {
        Grid best = *this;
        Grid candidate = *this;
        for (int k = 1; k < 8; ++k) {
            if (k == 4) {
                candidate = flipped_horizontal();
            } else {
                candidate.rotate90();
            }
            if (candidate < best) best = candidate;
        }
        return best;
    }
};

#endif // Grid_HPP
