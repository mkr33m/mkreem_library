#ifndef DynamicSegtree2D_HPP
#define DynamicSegtree2D_HPP

#include <cassert>
#include <cstddef>
#include <vector>
#include <limits>
#include <stdexcept>
#include <type_traits>

// 更新座標を先読みしない可換モノイドの二次元動的セグ木。
// 外側の各区間で、異なる y 座標 1 個につき内側のノードを 1 個だけ使う。
template <typename S, auto op, auto e, typename Coord = long long>
class DynamicSegtree2D {
    static_assert(std::is_integral_v<Coord> && !std::is_same_v<Coord, bool>);
    using U = std::make_unsigned_t<Coord>;
    using Id = unsigned;
    struct Column {
        Coord y;
        Id child[2];
        S value, product;
    };
    struct Row {
        Coord x;
        Id child[2], root;
        bool leaf() const { return child[0] == 0 && child[1] == 0; }
    };
    // 少数の大きなブロックに分け、ノード参照を保ったまま成長させる。
    // 全体を倍増する方式のような再確保時の大きな一時領域も要らない。
    template <class Node>
    struct Pool {
        static constexpr Id block = 2048;
        std::vector<std::vector<Node>> data;
        Id count = 0;

        Pool() = default;
        Pool(Pool&&) = default;
        Pool(const Pool& other) : data(other.data), count(other.count) {
            if (count) data.back().reserve(block);
        }
        Pool& operator=(Pool other) {
            data.swap(other.data);
            count = other.count;
            return *this;
        }
        void clear() {
            data.clear();
            count = 0;
        }
        Node& operator[](Id i) { return data[i / block][i % block]; }
        const Node& operator[](Id i) const { return data[i / block][i % block]; }
        Id append(const Node& v) {
            if (count == std::numeric_limits<Id>::max())
                throw std::length_error("DynamicSegtree2D: node limit exceeded");
            if (count % block == 0) {
                data.emplace_back();
                data.back().reserve(block);
            }
            data.back().push_back(v);
            return ++count;
        }
    };
    Pool<Row> rows_;
    Pool<Column> cols_;
    Coord xl_, xr_, yl_, yr_;
    Id root_ = 0;
    std::size_t size_ = 0;

    static Coord mid(Coord l, Coord r) {
        return l + Coord(U(U(r) - U(l)) >> 1);
    }

    Id single(Coord x, Coord y, const S& v) {
        Id k = cols_.append({y, {0, 0}, v, v});
        return rows_.append({x, {0, 0}, k});
    }

    S lookup(Id i, Coord y) const {
        Coord l = yl_, r = yr_;
        while (i) {
            const Column& c = cols_[i - 1];
            if (c.y == y) return c.value;
            Coord m = mid(l, r);
            i = c.child[y >= m];
            if (y < m) r = m;
            else l = m;
        }
        return e();
    }

    // 各節点自身にも 1 座標を保持する。残りの座標だけを左右に分ける。
    // 同じ y が既にあれば false を返す。
    template <bool Add>
    bool write(Id& i, Coord l, Coord r, Coord y, const S& v) {
        if (!i) {
            i = cols_.append({y, {0, 0}, v, v});
            return true;
        }
        Column& c = cols_[i - 1];
        bool inserted = false;
        if (c.y == y) {
            if constexpr (Add) c.value = op(c.value, v);
            else c.value = v;
        } else {
            Coord m = mid(l, r);
            inserted = y < m ? write<Add>(c.child[0], l, m, y, v)
                             : write<Add>(c.child[1], m, r, y, v);
        }
        if constexpr (Add) {
            c.product = op(c.product, v);
        } else {
            c.product = c.value;
            for (Id j : c.child)
                if (j) c.product = op(c.product, cols_[j - 1].product);
        }
        return inserted;
    }

    // set のときだけ、部分木の同じ y にある値の積を親に返す。
    template <bool Add>
    S update(Id& i, Coord l, Coord r, Coord x, Coord y, const S& v) {
        if (!i) {
            i = single(x, y, v);
            ++size_;
            return v;
        }
        Row& a = rows_[i - 1];
        const Coord m = mid(l, r);
        if (a.leaf()) {
            const Column& c = cols_[a.root - 1];
            if (m == l || (a.x == x && c.y == y)) {
                if (write<Add>(a.root, yl_, yr_, y, v)) ++size_;
                return v;
            }
            // 1 点しかない区間では行方向の分割を保留しておく。
            a.child[a.x >= m] = single(a.x, c.y, c.value);
        }
        const bool side = x >= m;
        S value = update<Add>(a.child[side], side ? m : l, side ? r : m, x, y, v);
        if constexpr (!Add) {
            if (Id other = a.child[!side])
                value = op(value, lookup(rows_[other - 1].root, y));
        }
        write<Add>(a.root, yl_, yr_, y, value);
        return value;
    }

    void fold_y(Id i, Coord l, Coord r, Coord a, Coord b, S& acc) const {
        const Column& c = cols_[i - 1];
        if (a <= l && r <= b) {
            acc = op(acc, c.product);
            return;
        }
        if (a <= c.y && c.y < b) acc = op(acc, c.value);
        Coord m = mid(l, r);
        if (a < m && c.child[0]) fold_y(c.child[0], l, m, a, b, acc);
        if (m < b && c.child[1]) fold_y(c.child[1], m, r, a, b, acc);
    }
    void fold_x(Id i, Coord l, Coord r, Coord a, Coord b, Coord d, Coord u, S& acc) const {
        const Row& row = rows_[i - 1];
        if (row.leaf() || (a <= l && r <= b)) {
            if (!row.leaf() || (a <= row.x && row.x < b))
                fold_y(row.root, yl_, yr_, d, u, acc);
            return;
        }
        Coord m = mid(l, r);
        if (a < m && row.child[0]) fold_x(row.child[0], l, m, a, b, d, u, acc);
        if (m < b && row.child[1]) fold_x(row.child[1], m, r, a, b, d, u, acc);
    }

public:
    DynamicSegtree2D(Coord h, Coord w) : DynamicSegtree2D(0, h, 0, w) {}
    DynamicSegtree2D(Coord xl, Coord xr, Coord yl, Coord yr)
        : xl_(xl), xr_(xr), yl_(yl), yr_(yr) {
        assert(xl <= xr && yl <= yr);
    }
    std::size_t size() const { return size_; }
    bool empty() const { return root_ == 0; }
    void clear() {
        rows_.clear();
        cols_.clear();
        root_ = 0;
        size_ = 0;
    }

    void set(Coord x, Coord y, const S& value) {
        assert(xl_ <= x && x < xr_ && yl_ <= y && y < yr_);
        update<false>(root_, xl_, xr_, x, y, value);
    }
    void add(Coord x, Coord y, const S& value) {
        assert(xl_ <= x && x < xr_ && yl_ <= y && y < yr_);
        update<true>(root_, xl_, xr_, x, y, value);
    }
    S get(Coord x, Coord y) const {
        assert(xl_ <= x && x < xr_ && yl_ <= y && y < yr_);
        Coord l = xl_, r = xr_;
        Id i = root_;
        while (i) {
            const Row& a = rows_[i - 1];
            if (a.leaf()) return a.x == x ? lookup(a.root, y) : e();
            Coord m = mid(l, r);
            i = a.child[x >= m];
            if (x < m) r = m;
            else l = m;
        }
        return e();
    }
    S all_prod() const {
        return empty() ? e() : cols_[rows_[root_ - 1].root - 1].product;
    }
    S prod(Coord xl, Coord xr, Coord yl, Coord yr) const {
        assert(xl_ <= xl && xl <= xr && xr <= xr_ && yl_ <= yl && yl <= yr && yr <= yr_);
        S acc = e();
        if (root_ && xl < xr && yl < yr) fold_x(root_, xl_, xr_, xl, xr, yl, yr, acc);
        return acc;
    }
};

#endif // DynamicSegtree2D_HPP
