#ifndef RollingHash2D_HPP
#define RollingHash2D_HPP

#include <string>
#include "../Others/GridRect.hpp"
#include "RollingHash.hpp"

template<int K = 1>
class RollingHash2DContext {
    using A = rolling_hash_detail::Arithmetic<K>;
    using Axis = RollingHashContext<K>;
    Axis row_, column_;
    static Axis default_column() {
        static thread_local const Axis column =
            Axis::from_seed(rolling_hash_detail::random_seed() ^ 0x6a09e667f3bcc909ULL);
        return column;
    }
public:
    RollingHash2DContext() : RollingHash2DContext(Axis{}, default_column()) {}
    RollingHash2DContext(Axis row, Axis column) : row_(std::move(row)), column_(std::move(column)) {
        for (int i = 0; i < K; ++i) {
            if (A::component(row_.base(), i) == A::component(column_.base(), i))
                throw std::invalid_argument("row and column bases must differ");
        }
    }
    static RollingHash2DContext from_seed(unsigned long long seed) {
        return {Axis::from_seed(seed), Axis::from_seed(seed ^ 0x6a09e667f3bcc909ULL)};
    }
    const Axis& row() const { return row_; }
    const Axis& column() const { return column_; }
};

template<int K = 1, class T = char>
struct BasicHashValue2D {
    using H = typename rolling_hash_detail::Arithmetic<K>::H;
    H hash{};
    int height = 0, width = 0;
    H row_base{}, column_base{};
    bool operator==(const BasicHashValue2D& b) const {
        return height == b.height && width == b.width && hash == b.hash &&
               row_base == b.row_base && column_base == b.column_base;
    }
    bool operator!=(const BasicHashValue2D& b) const { return !(*this == b); }
};
using HashValue2D = BasicHashValue2D<>;

namespace rolling_hash_detail {
template<class T>
using Rows = std::vector<std::conditional_t<std::is_same_v<T, char>, std::string, std::vector<T>>>;

template<class Derived, class T, int K>
class GridQueries {
    using A = Arithmetic<K>;
    using H = typename A::H;
    using Value = BasicHashValue2D<K, T>;
    const Derived& self() const { return static_cast<const Derived&>(*this); }
    void check(const Value& v) const {
        ctx_.row().check(v.row_base);
        ctx_.column().check(v.column_base);
    }
protected:
    RollingHash2DContext<K> ctx_;
    int h_, w_;
    GridQueries(int h, int w, RollingHash2DContext<K> ctx)
        : ctx_(std::move(ctx)), h_(grid_detail::dimension(h)), w_(grid_detail::dimension(w)) {}
    static std::size_t cells(int h, int w) {
        const auto stride = static_cast<std::size_t>(w) + 1;
        constexpr auto max_cells = std::numeric_limits<std::ptrdiff_t>::max() / sizeof(H);
        if (static_cast<std::size_t>(h) + 1 > max_cells / stride)
            throw std::length_error("rolling hash grid");
        return (static_cast<std::size_t>(h) + 1) * stride;
    }
    H encode(T x) const {
        if constexpr (std::is_same_v<T, char>) return A::fill(1ULL + static_cast<unsigned char>(x));
        else return A::template encode<T>(x, ctx_.column().base());
    }
    Value pack(H v, int h, int w) const {
        return {v, h, w, ctx_.row().base(), ctx_.column().base()};
    }
public:
    using hash_type = H;
    using Context = RollingHash2DContext<K>;
    using HashValue = Value;
    const Context& context() const { return ctx_; }
    int height() const { return h_; }
    int width() const { return w_; }
    H get(int top, int bottom, int left, int right) const {
        return self().get(GridRect{top, bottom, left, right});
    }
    H all_hash() const { return self().get(GridRect{0, h_, 0, w_}); }
    Value value(GridRect rect) const { return pack(self().get(rect), rect.height(), rect.width()); }
    Value value() const { return pack(all_hash(), h_, w_); }
    bool equal(GridRect a, GridRect b) const { return value(a) == value(b); }
    template<class Other>
    bool equal(const Other& other, GridRect a, GridRect b) const {
        return value(a) == other.value(b);
    }
    H connect_horizontal(H left, H right, int right_width) const {
        assert(right_width >= 0);
        return A::add(A::mul(left, ctx_.column().power(right_width)), right);
    }
    H connect_vertical(H top, H bottom, int bottom_height) const {
        assert(bottom_height >= 0);
        return A::add(A::mul(top, ctx_.row().power(bottom_height)), bottom);
    }
    Value concat_horizontal(Value a, Value b) const {
        check(a);
        check(b);
        assert(a.height == b.height);
        if (b.width > INT_MAX - a.width) throw std::length_error("rolling hash width");
        return pack(connect_horizontal(a.hash, b.hash, b.width), a.height, a.width + b.width);
    }
    Value concat_vertical(Value a, Value b) const {
        check(a);
        check(b);
        assert(a.width == b.width);
        if (b.height > INT_MAX - a.height) throw std::length_error("rolling hash height");
        return pack(connect_vertical(a.hash, b.hash, b.height), a.height + b.height, a.width);
    }
};
} // namespace rolling_hash_detail

enum class HashTransform {
    Identity, Rotate90, Rotate180, Rotate270, FlipHorizontal, FlipVertical, Transpose, AntiTranspose
};

template<class T = char, int K = 1>
class BasicRollingHash2D
    : public rolling_hash_detail::GridQueries<BasicRollingHash2D<T, K>, T, K> {
    using Q = rolling_hash_detail::GridQueries<BasicRollingHash2D<T, K>, T, K>;
    using A = rolling_hash_detail::Arithmetic<K>;
    using H = typename A::H;
    using Value = BasicHashValue2D<K, T>;
    using Ctx = RollingHash2DContext<K>;
    using Rows = rolling_hash_detail::Rows<T>;
    using Q::h_;
    using Q::w_;
    using Q::ctx_;
    using Matches = std::vector<std::pair<int, int>>;
    struct Layout {
        bool transpose, flip_rows, flip_columns;
        GridRect map(GridRect r, int h, int w) const {
            if (transpose) {
                r = {r.left, r.right, r.top, r.bottom};
                std::swap(h, w);
            }
            if (flip_rows) r = {h - r.bottom, h - r.top, r.left, r.right};
            if (flip_columns) r = {r.top, r.bottom, w - r.right, w - r.left};
            return r;
        }
    };
    // Grid と同じく正の角は反時計回り。転置後の座標で反転を指定する。
    static constexpr Layout layouts_[8] = {
        {false, false, false}, {true, true, false}, {false, true, true}, {true, false, true},
        {false, false, true}, {false, true, false}, {true, false, false}, {true, true, true}
    };
    mutable std::array<std::vector<H>, 8> tables_;

    template<class Cell>
    void build(int k, int h, int w, Cell cell) const {
        const auto count = Q::cells(h, w);
        ctx_.row().prepare(h, false);
        ctx_.column().prepare(w, false);
        const H row_base = ctx_.row().base(), column_base = ctx_.column().base();
        const std::size_t stride = static_cast<std::size_t>(w) + 1;
        auto& v = tables_[k];
        v.assign(count, H{});
        int i = 0;
        for (std::size_t offset = 0; offset < count - stride; offset += stride, ++i) {
            H row{};
            for (int j = 0; j < w; ++j) {
                row = A::add(A::mul(row, column_base), cell(i, j));
                const auto pos = offset + j + 1;
                v[pos + stride] = A::add(A::mul(v[pos], row_base), row);
            }
        }
    }
    H rectangle(int k, int w, GridRect r) const {
        const auto& v = tables_[k];
        const std::size_t stride = static_cast<std::size_t>(w) + 1;
        const H factor = ctx_.row().powers()[r.height()];
        auto strip = [&](int j) {
            return A::sub(v[stride * r.bottom + j], A::mul(v[stride * r.top + j], factor));
        };
        return A::sub(strip(r.right), A::mul(strip(r.left), ctx_.column().powers()[r.width()]));
    }
    void check_pattern(const BasicRollingHash2D& pattern) const {
        ctx_.row().check(pattern.context().row().base());
        ctx_.column().check(pattern.context().column().base());
    }

public:
    using Transform = HashTransform;
    using Q::get;
    using Q::value;
    template<class Cell>
    BasicRollingHash2D(int h, int w, Cell cell, Ctx ctx = {}) : Q(h, w, std::move(ctx)) {
        build(0, h, w, [&](int i, int j) {
            if constexpr (std::is_same_v<T, char>) {
                // 旧 ByteAt と同じ変換。unsigned char への明示的な変換も許す。
                return A::fill(1ULL + static_cast<unsigned char>(cell(i, j)));
            } else {
                return this->encode(static_cast<T>(cell(i, j)));
            }
        });
    }
    explicit BasicRollingHash2D(const Rows& rows, Ctx ctx = {})
        : BasicRollingHash2D(grid_detail::dimension(rows.size()), grid_detail::rectangular_width(rows),
                             [&](int i, int j) { return rows[i][j]; }, std::move(ctx)) {}

    H get(GridRect rect) const {
        assert(rect.in_bounds(h_, w_));
        return rectangle(0, w_, rect);
    }
    void prepare(Transform transform) const {
        const int k = static_cast<int>(transform);
        assert(0 <= k && k < 8);
        if (!tables_[k].empty()) return;
        const Layout a = layouts_[k];
        const int h = a.transpose ? w_ : h_, w = a.transpose ? h_ : w_;
        // 元の表からセルの符号を復元する。入力グリッドやコールバックは保持しない。
        build(k, h, w, [&](int i, int j) {
            if (a.flip_rows) i = h - 1 - i;
            if (a.flip_columns) j = w - 1 - j;
            if (a.transpose) std::swap(i, j);
            return get(i, i + 1, j, j + 1);
        });
    }
    void prepare_all() const {
        for (int k = 1; k < 8; ++k) prepare(static_cast<Transform>(k));
    }
    Value value(GridRect rect, Transform transform) const {
        assert(rect.in_bounds(h_, w_));
        prepare(transform);
        const int k = static_cast<int>(transform);
        const Layout a = layouts_[k];
        const GridRect r = a.map(rect, h_, w_);
        return this->pack(rectangle(k, a.transpose ? h_ : w_, r), r.height(), r.width());
    }
    H get(GridRect rect, Transform transform) const { return value(rect, transform).hash; }
    H get_rotated(GridRect rect, int quarter_turns = 1) const {
        return get(rect, static_cast<Transform>(grid_detail::wrap_index(quarter_turns, 4)));
    }
    H get_flipped_horizontal(GridRect rect) const { return get(rect, Transform::FlipHorizontal); }
    H get_flipped_vertical(GridRect rect) const { return get(rect, Transform::FlipVertical); }

    Matches find_all(const BasicRollingHash2D& pattern) const {
        check_pattern(pattern);
        Matches matches;
        const int ph = pattern.height(), pw = pattern.width();
        if (ph > h_ || pw > w_) return matches;
        const H target = pattern.all_hash();
        for (long long i = 0; i <= h_ - ph; ++i)
            for (long long j = 0; j <= w_ - pw; ++j)
                if (get(i, i + ph, j, j + pw) == target) matches.emplace_back(i, j);
        return matches;
    }
    Matches find_all_transformed(const BasicRollingHash2D& pattern, bool reflections = true) const {
        check_pattern(pattern);
        std::vector<Value> targets;
        const int h = pattern.height(), w = pattern.width();
        for (int k = 0; k < (reflections ? 8 : 4); ++k) {
            if ((layouts_[k].transpose ? w : h) > h_ || (layouts_[k].transpose ? h : w) > w_) continue;
            const Value v = pattern.value({0, h, 0, w}, static_cast<Transform>(k));
            if (std::find(targets.begin(), targets.end(), v) == targets.end()) targets.push_back(v);
        }
        Matches matches;
        if (targets.empty()) return matches;
        for (long long i = 0; i <= h_; ++i) {
            for (long long j = 0; j <= w_; ++j) {
                for (const auto& v : targets) {
                    if (i + v.height <= h_ && j + v.width <= w_ &&
                        get(i, i + v.height, j, j + v.width) == v.hash) {
                        matches.emplace_back(i, j);
                        break;
                    }
                }
            }
        }
        return matches;
    }
};

class RollingHash2D : public BasicRollingHash2D<> {
public:
    using BasicRollingHash2D<>::BasicRollingHash2D;
    using BasicRollingHash2D<>::get;
    int height() const { return BasicRollingHash2D<>::height(); }
    int width() const { return BasicRollingHash2D<>::width(); }
    hash_type get(GridRect r) const { return BasicRollingHash2D<>::get(r); }
    hash_type get(int top, int bottom, int left, int right) const {
        return BasicRollingHash2D<>::get(top, bottom, left, right);
    }
    std::vector<std::pair<int, int>> find_all(const RollingHash2D& pattern) const {
        return BasicRollingHash2D<>::find_all(pattern);
    }
};
template<int K> using MultiRollingHash2D = BasicRollingHash2D<char, K>;
using DoubleRollingHash2D = MultiRollingHash2D<2>;
using TripleRollingHash2D = MultiRollingHash2D<3>;
template<class T, int K = 1> using SequenceRollingHash2D = BasicRollingHash2D<T, K>;

#endif // RollingHash2D_HPP
