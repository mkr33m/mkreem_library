#ifndef RectangleAddSum2D_HPP
#define RectangleAddSum2D_HPP

#include <algorithm>
#include <cstddef>
#include <stdexcept>
#include <type_traits>
#include <vector>

#include "../Others/GridRect.hpp"

// 長方形加算・長方形和。二次元差分の 4 種類の重みを 1 本の Fenwick 木にまとめる。
template<typename T = long long>
class RectangleAddSum2D {
    // 差分や座標との積が T を超えても、最後の答えが T に収まればよい。
    // 小さい整数も乗算前に unsigned int 以上に広げておく。
    static auto storage_zero() {
        if constexpr (std::is_integral_v<T>) return std::make_unsigned_t<decltype(+T{})>{};
#ifdef __SIZEOF_INT128__
        else if constexpr (std::is_same_v<T, __int128_t>) return __uint128_t{};
#endif
        else return T{};
    }
    using U = decltype(storage_zero());

    struct Node {
        U d{}, id{}, jd{}, ijd{};

        void merge(const Node& v) {
            d = d + v.d;
            id = id + v.id;
            jd = jd + v.jd;
            ijd = ijd + v.ijd;
        }
    };
    int h_ = 0, w_ = 0;
    std::vector<Node> bit_;

    std::size_t offset(int i) const { return std::size_t(i) * w_; }
    std::size_t cells() const {
        if (w_ && std::size_t(h_) > bit_.max_size() / w_)
            throw std::length_error("RectangleAddSum2D: grid too large");
        return offset(h_);
    }

    // l から昇って初めて r 以上になる節点は r の祖先でもある。
    // 共通部分では両端の寄与をまとめて 1 回だけ書く。
    template<class Visit>
    static void update_paths(int l, int r, int n, Visit visit) {
        for (; l < r; l |= l + 1) visit(l, 0);
        for (; r < l && r < n; r |= r + 1) visit(r, 1);
        for (; l < n; l |= l + 1) visit(l, 2);
    }

    void apply(int t, int b, int l, int r, U d) {
        // 左端のみ、右端のみ、両端を含む節点の順。行方向も同様。
        const U td = U(t) * d, bd = U(b) * d;
        auto weights = [&](U s, U is, Node* row) {
            row[0] = {s, is, U(l) * s, U(l) * is};
            row[1] = {U{} - s, U{} - is, U{} - U(r) * s, U{} - U(r) * is};
            row[2] = {U{}, U{}, row[0].jd + row[1].jd, row[0].ijd + row[1].ijd};
        };
        Node change[3][3];
        weights(d, td, change[0]);
        weights(U{} - d, U{} - bd, change[1]);
        weights(U{}, td - bd, change[2]);
        update_paths(t, b, h_, [&](int i, int x) {
            Node* row = bit_.data() + offset(i);
            update_paths(l, r, w_, [&](int j, int y) { row[j].merge(change[x][y]); });
        });
    }

    U cell(int i, int j) const {
        U res{};
        for (int x = i + 1; x; x &= x - 1) {
            const Node* row = bit_.data() + offset(x - 1);
            for (int y = j + 1; y; y &= y - 1) res = res + row[y - 1].d;
        }
        return res;
    }

    U accumulate(int b, int r) const {
        if (!b || !r) return U{};
        Node res;
        for (int x = b; x; x &= x - 1) {
            const Node* row = bit_.data() + offset(x - 1);
            for (int y = r; y; y &= y - 1) res.merge(row[y - 1]);
        }
        // 各差分 d[i][j] の寄与は (b-i)(r-j) 倍。
        return (U(b) * res.d - res.id) * U(r) - U(b) * res.jd + res.ijd;
    }

public:
    RectangleAddSum2D() = default;
    RectangleAddSum2D(int h, int w) : h_(grid_detail::dimension(h)), w_(grid_detail::dimension(w)) {
        bit_.resize(cells());
    }

    template<class CellAt>
    RectangleAddSum2D(int h, int w, CellAt at)
        : h_(grid_detail::dimension(h)), w_(grid_detail::dimension(w)) {
        if (empty()) return;
        bit_.reserve(cells());
        std::vector<U> above(w_);
        for (int i = 0; i < h_; ++i) {
            U prev{};
            for (int j = 0; j < w_; ++j) {
                const U v = U(T(at(i, j))), diff = v - prev, d = diff - above[j];
                prev = v;
                above[j] = diff;
                const U id = U(i) * d;
                bit_.push_back({d, id, U(j) * d, U(j) * id});
            }
            Node* row = bit_.data() + offset(i);
            for (int j = 0; j < w_; ++j) {
                const int p = j | (j + 1);
                if (p < w_) row[p].merge(row[j]);
            }
        }
        for (int i = 0; i < h_; ++i) {
            const int p = i | (i + 1);
            if (p >= h_) continue;
            Node* to = bit_.data() + offset(p);
            const Node* from = bit_.data() + offset(i);
            for (int j = 0; j < w_; ++j) to[j].merge(from[j]);
        }
    }
    template<class V>
    explicit RectangleAddSum2D(const std::vector<std::vector<V>>& a)
        : RectangleAddSum2D(grid_detail::dimension(a.size()), grid_detail::rectangular_width(a),
                            [&](int i, int j) { return a[i][j]; }) {}

    int height() const { return h_; }
    int width() const { return w_; }
    bool empty() const { return !h_ || !w_; }
    void clear() { std::fill(bit_.begin(), bit_.end(), Node{}); }

    void add(GridRect rect, T v) {
        assert(rect.in_bounds(h_, w_));
        if (rect.height() && rect.width())
            apply(rect.top, rect.bottom, rect.left, rect.right, U(v));
    }
    void add(int t, int b, int l, int r, T v) { add({t, b, l, r}, v); }
    void add(int i, int j, T v) {
        assert(0 <= i && i < h_ && 0 <= j && j < w_);
        apply(i, i + 1, j, j + 1, U(v));
    }
    T get(int i, int j) const {
        assert(0 <= i && i < h_ && 0 <= j && j < w_);
        return T(cell(i, j));
    }
    void set(int i, int j, T v) {
        assert(0 <= i && i < h_ && 0 <= j && j < w_);
        apply(i, i + 1, j, j + 1, U(v) - cell(i, j));
    }
    T prefix(int b, int r) const {
        assert(0 <= b && b <= h_ && 0 <= r && r <= w_);
        return T(accumulate(b, r));
    }
    T total() const { return prefix(h_, w_); }
    T sum(GridRect rect) const {
        assert(rect.in_bounds(h_, w_));
        const auto [t, b, l, r] = rect;
        if (t == b || l == r) return T{};
        if (b - t == 1 && r - l == 1) return T(cell(t, l));
        return T((accumulate(b, r) - accumulate(t, r)) - (accumulate(b, l) - accumulate(t, l)));
    }
    T sum(int t, int b, int l, int r) const { return sum({t, b, l, r}); }
};

#endif // RectangleAddSum2D_HPP
