#ifndef LazyGrid_HPP
#define LazyGrid_HPP

#include "Grid.hpp"

template<typename T>
class LazyGrid {
    Grid<T> data_;
    grid_detail::Transform transform_;

public:
    using Coord = typename Grid<T>::Coord;
    using Row = typename Grid<T>::Row;
    using reference = typename Grid<T>::reference;
    using const_reference = typename Grid<T>::const_reference;

    LazyGrid() = default;
    explicit LazyGrid(Grid<T> grid)
        : data_(std::move(grid)), transform_(data_.height(), data_.width()) {}
    LazyGrid(int h, int w, const T& value = T{}) : LazyGrid(Grid<T>(h, w, value)) {}
    explicit LazyGrid(const std::vector<Row>& rows) : LazyGrid(Grid<T>(rows)) {}
    LazyGrid(std::initializer_list<Row> rows) : LazyGrid(Grid<T>(rows)) {}
    explicit LazyGrid(std::vector<std::string> rows, char padding = ' ')
        : LazyGrid(Grid<T>(std::move(rows), padding)) {}

    LazyGrid(std::initializer_list<const char*> rows, char padding = ' ')
        : LazyGrid(Grid<T>(rows, padding)) {}

    int height() const { return transform_.height(); }
    int width() const { return transform_.width(); }
    std::size_t get_H() const { return height(); }
    std::size_t get_W() const { return width(); }
    std::size_t size() const { return data_.size(); }
    bool empty() const { return data_.empty(); }
    bool in_bounds(long long i, long long j) const {
        return 0 <= i && i < height() && 0 <= j && j < width();
    }

    Coord original_to_current(int i, int j) const { return transform_.original_to_current(i, j); }
    Coord current_to_original(int i, int j) const { return transform_.current_to_original(i, j); }
    int offset_i() const { return transform_.offset_i(); }
    int offset_j() const { return transform_.offset_j(); }

    reference operator()(int i, int j) {
        const auto [row, col] = current_to_original(i, j);
        return data_(row, col);
    }
    const_reference operator()(int i, int j) const {
        const auto [row, col] = current_to_original(i, j);
        return data_(row, col);
    }
    T get(int i, int j) const { return (*this)(i, j); }
    void set(int i, int j, T value) { (*this)(i, j) = value; }

    void transpose() { transform_.transpose(); }
    void left_right_flip() { transform_.flip(1); }
    void upside_down() { transform_.flip(0); }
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
    void shift(long long di, long long dj) { transform_.shift(di, dj); }
    void parallel_shift(int di, int dj) { shift(di, dj); }

    Grid<T> materialize() const {
        Grid<T> result(height(), width());
        for (int i = 0; i < height(); ++i) {
            for (int j = 0; j < width(); ++j) result.grid_[i][j] = (*this)(i, j);
        }
        result.transform_ = transform_;
        return result;
    }
};

#endif // LazyGrid_HPP
