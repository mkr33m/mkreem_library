#ifndef PrefixSum2D_HPP
#define PrefixSum2D_HPP

#include <iostream>
#include <type_traits>
#include <utility>
#include <vector>
#include "../Others/detail/default_io.hpp"

#include "../Others/GridRect.hpp"

template<typename T = long long>
class PrefixSum2D {
    int h_, w_;
    std::size_t stride_;
    // 値を全て上書きするので、算術型の全域ゼロ埋めを省く。境界だけ明示的に初期化する。
    struct Entry {
        T value;
        Entry() {}
    };
    std::vector<Entry> prefix_;

    std::size_t index(int i, int j) const {
        return static_cast<std::size_t>(i) * stride_ + j;
    }

    // 符号付き整数の途中の差は T からあふれ得る。符号なしで演算し、最後に T に戻す。
    static T rectangle_sum(const T& br, const T& tr, const T& bl, const T& tl) {
        if constexpr (std::is_integral_v<T> && std::is_signed_v<T>) {
            using U = std::make_unsigned_t<T>;
            return static_cast<T>((U(br) - U(tr)) - (U(bl) - U(tl)));
        } else {
            return (br - tr) - (bl - tl);
        }
    }

    // 区間長を完全な周期と残りに分ける。残りは境界で高々 2 区間に分かれる。
    struct Part {
        int first, last;
        unsigned long long copies;
    };

    static T repeat(const T& value, unsigned long long copies) {
        if (copies == 1) return value;
        // 2^63 個の -1 の和は long long に収まるが、個数は収まらない。
        if constexpr (std::is_integral_v<T> && sizeof(T) <= sizeof(long long)) {
            if constexpr (std::is_signed_v<T>) return static_cast<T>(static_cast<__int128>(value) * copies);
            else return static_cast<T>(value * copies);
        } else {
            return value * static_cast<T>(copies);
        }
    }

    static int split(long long first, long long last, int n, Part* parts) {
        const auto length = static_cast<unsigned long long>(last) - static_cast<unsigned long long>(first);
        const auto full = length / n;
        const int extra = static_cast<int>(length % n);
        int count = 0;
        if (full) parts[count++] = {0, n, full};
        if (extra) {
            int start = static_cast<int>(first % n);
            if (start < 0) start += n;
            if (extra <= n - start) {
                parts[count++] = {start, start + extra, 1};
            } else {
                parts[count++] = {start, n, 1};
                parts[count++] = {0, extra - (n - start), 1};
            }
        }
        return count;
    }

public:
    // cell は行優先で各マスにつき 1 回だけ呼ぶ。
    template<typename CellAt>
    PrefixSum2D(int h, int w, CellAt cell)
        : h_(grid_detail::dimension(h)), w_(grid_detail::dimension(w)),
          stride_(static_cast<std::size_t>(w_) + 1),
          prefix_(grid_detail::padded_size(h_, w_)) {
        for (std::size_t j = 0; j < stride_; ++j) prefix_[j].value = T{};
        for (int i = 0; i < h_; ++i) {
            const auto above = prefix_.begin() + index(i, 0);
            const auto out = above + stride_;
            out[0].value = T{};
            T row_sum{};
            for (int j = 0; j < w_; ++j) {
                row_sum = row_sum + static_cast<T>(cell(i, j));
                out[j + 1].value = above[j + 1].value + row_sum;
            }
        }
    }

    template<typename Row, typename Map>
    PrefixSum2D(const std::vector<Row>& rows, Map map)
        : PrefixSum2D(grid_detail::dimension(rows.size()), grid_detail::rectangular_width(rows),
                      [&](int i, int j) { return map(rows[i][j]); }) {}

    template<typename U>
    explicit PrefixSum2D(const std::vector<std::vector<U>>& rows)
        : PrefixSum2D(rows, [](const U& x) -> const U& { return x; }) {}

    // Grid / LazyGrid も配列にコピーせずに読む。
    template<typename Board, typename Map, typename = decltype(std::declval<const Board&>().height())>
    PrefixSum2D(const Board& grid, Map map)
        : PrefixSum2D(grid.height(), grid.width(), [&](int i, int j) { return map(grid(i, j)); }) {}

    template<typename Board, typename = decltype(std::declval<const Board&>()(0, 0))>
    explicit PrefixSum2D(const Board& grid)
        : PrefixSum2D(grid.height(), grid.width(), [&](int i, int j) { return grid(i, j); }) {}

    template<typename Board, typename Value>
    static PrefixSum2D count(const Board& board, const Value& value) {
        return PrefixSum2D(board, [&](const auto& x) { return x == value; });
    }

    static PrefixSum2D read(int h, int w, std::istream& in = std::cin) {
        return PrefixSum2D(h, w, [&](int, int) {
            T x{};
            if (!contest_io_detail::read_fast(in, x)) in >> x;
            assert(in);
            return x;
        });
    }

    int height() const { return h_; }
    int width() const { return w_; }

    T prefix(int bottom, int right) const {
        assert(0 <= bottom && bottom <= h_ && 0 <= right && right <= w_);
        return prefix_[index(bottom, right)].value;
    }
    T total() const { return prefix_.back().value; }

    T sum(GridRect rect) const {
        assert(rect.in_bounds(h_, w_));
        const auto top = index(rect.top, 0), bottom = index(rect.bottom, 0);
        return rectangle_sum(prefix_[bottom + rect.right].value, prefix_[top + rect.right].value,
                             prefix_[bottom + rect.left].value, prefix_[top + rect.left].value);
    }
    T sum(int top, int bottom, int left, int right) const {
        return sum(GridRect{top, bottom, left, right});
    }
    T row_sum(int i) const {
        assert(0 <= i && i < h_);
        return prefix(i + 1, w_) - prefix(i, w_);
    }
    T column_sum(int j) const {
        assert(0 <= j && j < w_);
        return prefix(h_, j + 1) - prefix(h_, j);
    }

    T sum_clipped(GridRect rect) const { return sum(rect.clipped(h_, w_)); }
    T sum_clipped(long long top, long long bottom, long long left, long long right) const {
        return sum(grid_detail::clip_rect(top, bottom, left, right, h_, w_));
    }

    // 原点から上下左右に盤面を敷き詰める。巨大な絶対座標の累積和を作らない。
    T sum_periodic(long long top, long long bottom, long long left, long long right) const {
        assert(top <= bottom && left <= right);
        if (top == bottom || left == right) return T{};
        assert(h_ > 0 && w_ > 0);
        Part rows[3], cols[3];
        const int nr = split(top, bottom, h_, rows), nc = split(left, right, w_, cols);
        T answer{};
        for (int i = 0; i < nr; ++i) {
            for (int j = 0; j < nc; ++j) {
                const T x = sum(rows[i].first, rows[i].last, cols[j].first, cols[j].last);
                answer = answer + repeat(repeat(x, rows[i].copies), cols[j].copies);
            }
        }
        return answer;
    }

    template<typename F>
    void for_each_window(int h, int w, F&& f) const {
        assert(h > 0 && w > 0);
        if (h > h_ || w > w_) return;
        for (int i = 0; i <= h_ - h; ++i) {
            const auto top = prefix_.begin() + index(i, 0);
            const auto bottom = top + index(h, 0);
            for (int j = 0; j <= w_ - w; ++j) {
                const T value = rectangle_sum(bottom[j + w].value, top[j + w].value,
                                              bottom[j].value, top[j].value);
                f(i, j, value);
            }
        }
    }
};

template<typename T>
PrefixSum2D(const std::vector<std::vector<T>>&) -> PrefixSum2D<T>;

#endif // PrefixSum2D_HPP
