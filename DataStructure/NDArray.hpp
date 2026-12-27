#ifndef NDArray_HPP
#define NDArray_HPP

#include <algorithm>
#include <array>
#include <cassert>
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <tuple>
#include <type_traits>
#include <utility>
#include <vector>

// 最後の軸が連続する固定次元・可変長の配列。各軸は int、総要素数は size_t。
template <class T, std::size_t D>
class ArrayND {
    static_assert(D > 0, "ArrayND requires at least one dimension");
    static_assert(!std::is_same_v<T, bool>, "Use ArrayND<unsigned char, D> for contiguous flags");

public:
    using value_type = T;
    using shape_type = std::array<int, D>;

private:
    shape_type shape_{};
    std::vector<T> values_;

    template <class I>
    static int dimension(I n) {
        static_assert(std::is_integral_v<I>, "ArrayND dimensions must be integers");
        if constexpr (std::numeric_limits<I>::digits > std::numeric_limits<int>::digits)
            if (n > I(std::numeric_limits<int>::max())) throw std::length_error("ArrayND dimension");
        if constexpr (std::is_signed_v<I>)
            if (n < 0) throw std::length_error("ArrayND dimension");
        return int(n);
    }

    static std::size_t volume(const shape_type& shape) {
        // 後ろの軸が 0 なら、先頭の軸の積が size_t に収まらなくても空配列になる。
        const int minimum = *std::min_element(shape.begin(), shape.end());
        if (minimum < 0) throw std::length_error("ArrayND dimension");
        if (minimum == 0) return 0;
        std::size_t n = 1;
        for (int length : shape) {
            if (n > std::vector<T>().max_size() / length)
                throw std::length_error("ArrayND size");
            n *= length;
        }
        return n;
    }

    // 最後の引数だけが初期値。各軸の型は互いに異なってもよい。
    template <class Tuple, std::size_t... I>
    ArrayND(const Tuple& args, std::index_sequence<I...>)
        : ArrayND(shape_type{dimension(std::get<I>(args))...}, std::get<D>(args)) {}

    static shape_type as_shape(const int (&shape)[D]) {
        shape_type result;
        std::copy_n(shape, D, result.begin());
        return result;
    }

    template <class I>
    std::size_t flatten(const std::array<I, D>& pos) const {
        std::size_t k = 0;
        for (std::size_t i = 0; i < D; ++i) {
            const auto x = static_cast<std::size_t>(pos[i]);
            assert(x < static_cast<std::size_t>(shape_[i]));
            k = k * shape_[i] + x;
        }
        return k;
    }

public:
    ArrayND() = default;
    // Array2D<int> a({h, w}) とコピー構築の曖昧さを解消する。
    explicit ArrayND(const int (&shape)[D]) : ArrayND(as_shape(shape)) {}
    explicit ArrayND(const shape_type& shape) : shape_(shape), values_(volume(shape)) {}
    ArrayND(const shape_type& shape, const T& value) : shape_(shape), values_(volume(shape), value) {}

    template <class... I, std::enable_if_t<sizeof...(I) == D && (std::is_integral_v<I> && ...), int> = 0>
    explicit ArrayND(I... sizes) : ArrayND(shape_type{dimension(sizes)...}) {}

    template <class I, class... Args, std::enable_if_t<std::is_integral_v<I> && sizeof...(Args) == D, int> = 0>
    ArrayND(I first, const Args&... args)
        : ArrayND(std::tie(first, args...), std::make_index_sequence<D>{}) {}

    // ムーブ元を既定構築と同じ空配列に戻す。コピーに失敗しても代入先の形状を保つ。
    ArrayND(const ArrayND&) = default;
    ArrayND(ArrayND&& other) noexcept { swap(other); }
    ArrayND& operator=(ArrayND other) noexcept {
        swap(other);
        return *this;
    }
    void swap(ArrayND& other) noexcept {
        shape_.swap(other.shape_);
        values_.swap(other.values_);
    }

    shape_type shape() const { return shape_; }
    std::size_t size() const { return values_.size(); }
    int size(std::size_t axis) const {
        assert(axis < D);
        return shape_[axis];
    }
    bool empty() const { return values_.empty(); }
    T* data() { return values_.data(); }
    const T* data() const { return values_.data(); }
    auto begin() { return values_.begin(); }
    auto end() { return values_.end(); }
    auto begin() const { return values_.begin(); }
    auto end() const { return values_.end(); }
    void fill(const T& value) { std::fill(begin(), end(), value); }

    std::size_t index(const shape_type& pos) const { return flatten(pos); }
    template <class... I>
    std::size_t index(I... pos) const {
        static_assert(sizeof...(I) == D && (std::is_integral_v<I> && ...), "Invalid ArrayND indices");
        return flatten(std::array<std::size_t, D>{static_cast<std::size_t>(pos)...});
    }
    shape_type position(std::size_t k) const {
        assert(k < size());
        shape_type pos;
        for (std::size_t i = D - 1; i > 0; --i) {
            pos[i] = int(k % shape_[i]);
            k /= shape_[i];
        }
        pos[0] = int(k);
        return pos;
    }

    template <class... I>
    T& operator()(I... pos) { return values_[index(pos...)]; }
    template <class... I>
    const T& operator()(I... pos) const { return values_[index(pos...)]; }
    T& operator[](std::size_t k) {
        assert(k < size());
        return values_[k];
    }
    const T& operator[](std::size_t k) const {
        assert(k < size());
        return values_[k];
    }

    // 2 次元専用。行は非所有の参照、列は独立したコピー。
    template <class U>
    class Row {
        U* ptr_;
        std::size_t n_;
    public:
        Row(U* ptr, int i, int width) : ptr_(ptr), n_(width) {
            if (n_) ptr_ += i * n_;
        }
        U* data() const { return ptr_; }
        U* begin() const { return ptr_; }
        U* end() const { return n_ ? ptr_ + n_ : ptr_; }
        std::size_t size() const { return n_; }
        bool empty() const { return n_ == 0; }
        U& operator[](std::size_t j) const {
            assert(j < n_);
            return ptr_[j];
        }
    };
    Row<T> row(int i) & {
        static_assert(D == 2, "row requires two dimensions");
        assert(0 <= i && i < shape_[0]);
        return {data(), i, shape_[1]};
    }
    Row<const T> row(int i) const & {
        static_assert(D == 2, "row requires two dimensions");
        assert(0 <= i && i < shape_[0]);
        return {data(), i, shape_[1]};
    }
    void row(int) const && = delete;
    std::vector<T> column(int j) const {
        static_assert(D == 2, "column requires two dimensions");
        assert(0 <= j && j < shape_[1]);
        std::vector<T> result;
        result.reserve(shape_[0]);
        for (int i = 0; i < shape_[0]; ++i) result.push_back((*this)(i, j));
        return result;
    }
};

template <class T>
using Array2D = ArrayND<T, 2>;
template <class T>
using Array3D = ArrayND<T, 3>;

#endif // NDArray_HPP
