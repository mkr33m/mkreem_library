#ifndef DynamicSegtree2D_HPP
#define DynamicSegtree2D_HPP

#include <cassert>
#include <cstddef>
#include <vector>
#include <limits>
#include <stdexcept>
#include <type_traits>

// 更新座標を先読みしない可換モノイドの二次元動的セグ木。
// 外木は分岐点と葉だけを保持し、分岐を追加した時点の内木は書き込みまで共有する。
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
        Coord lo, hi; // 実際に登録された x の最小値・最大値（両端を含む）
        Id child[2], root, shared_until;
        bool leaf() const { return lo == hi; }
        bool side(Coord x) const { return U(x ^ lo) > U(x ^ hi); }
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
        return rows_.append({x, x, {0, 0}, k, 0});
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

    // 共有開始時点の番号以下の子は上書きせず、その経路だけを複製する。
    Id writable(Id& child, Id shared_until) {
        if (child <= shared_until) child = cols_.append(cols_[child - 1]);
        return child;
    }

    // 各節点自身にも 1 座標を保持する。残りの座標だけを左右に分ける。
    // 同じ y が既にあれば false を返す。
    template <bool Add>
    bool write(Id i, Coord l, Coord r, Coord y, const S& v, Id shared_until) {
        // add は可換性により、下りがけに積を確定できる。
        if constexpr (Add) {
            for (;;) {
                Column& c = cols_[i - 1];
                c.product = op(c.product, v);
                if (c.y == y) {
                    c.value = op(c.value, v);
                    return false;
                }
                const Coord m = mid(l, r);
                Id& child = c.child[y >= m];
                if (!child) {
                    child = cols_.append({y, {0, 0}, v, v});
                    return true;
                }
                i = writable(child, shared_until);
                if (y < m) r = m;
                else l = m;
            }
        } else {
            Column& c = cols_[i - 1];
            bool inserted = false;
            if (c.y == y) {
                c.value = v;
            } else {
                const Coord m = mid(l, r);
                Id& child = c.child[y >= m];
                if (!child) {
                    child = cols_.append({y, {0, 0}, v, v});
                    inserted = true;
                } else {
                    inserted = write<false>(writable(child, shared_until), y < m ? l : m,
                                            y < m ? m : r, y, v, shared_until);
                }
            }
            c.product = c.value;
            for (Id j : c.child)
                if (j) c.product = op(c.product, cols_[j - 1].product);
            return inserted;
        }
    }

    // set のときだけ、部分木の同じ y にある値の積を親に返す。
    template <bool Add>
    S update(Id& start, Coord x, Coord y, const S& v) {
        if (!start) {
            start = single(x, y, v);
            ++size_;
            return v;
        }
        Id* link = &start;
        for (;;) {
            Id& i = *link;
            Row& a = rows_[i - 1];
            if (a.leaf() && x == a.lo) {
                if (write<Add>(a.root, yl_, yr_, y, v, a.shared_until)) ++size_;
                return v;
            }
            const U left = U(x ^ a.lo), right = U(x ^ a.hi);
            // 両端との最上位の相違ビットが既存の分岐より上なら親を挿入する。
            // 異なる側の端点との xor は必ず大きい。符号をまたぐ場合も同じ。
            if (left > U(a.lo ^ a.hi) && right > U(a.lo ^ a.hi)) {
                const bool before = x < a.lo;
                const Id leaf = single(x, y, v);
                const Id l = before ? leaf : i, r = before ? i : leaf;
                // 旧ノードの根は引き続き専有し、その子孫だけを新しい親と共有する。
                const Column& root = cols_[a.root - 1];
                if (root.child[0] || root.child[1]) a.shared_until = cols_.count;
                Id parent = cols_.append(root);
                write<true>(parent, yl_, yr_, y, v, a.shared_until);
                i = rows_.append({before ? x : a.lo, before ? a.hi : x, {l, r}, parent, a.shared_until});
                ++size_;
                if constexpr (Add) return v;
                else return op(lookup(a.root, y), v);
            }
            const bool side = left > right;
            if (x < a.lo) a.lo = x;
            if (a.hi < x) a.hi = x;
            if constexpr (Add) {
                write<true>(a.root, yl_, yr_, y, v, a.shared_until);
                link = &a.child[side];
            } else {
                S value = update<false>(a.child[side], x, y, v);
                value = op(value, lookup(rows_[a.child[!side] - 1].root, y));
                write<false>(a.root, yl_, yr_, y, value, a.shared_until);
                return value;
            }
        }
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
    void fold_x(Id i, Coord a, Coord b, Coord d, Coord u, S& acc) const {
        const Row& row = rows_[i - 1];
        if (row.hi < a || b <= row.lo) return;
        if (a <= row.lo && row.hi < b) {
            fold_y(row.root, yl_, yr_, d, u, acc);
            return;
        }
        fold_x(row.child[0], a, b, d, u, acc);
        fold_x(row.child[1], a, b, d, u, acc);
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
        update<false>(root_, x, y, value);
    }
    void add(Coord x, Coord y, const S& value) {
        assert(xl_ <= x && x < xr_ && yl_ <= y && y < yr_);
        update<true>(root_, x, y, value);
    }
    S get(Coord x, Coord y) const {
        assert(xl_ <= x && x < xr_ && yl_ <= y && y < yr_);
        Id i = root_;
        while (i) {
            const Row& a = rows_[i - 1];
            if (x < a.lo || a.hi < x) break;
            if (a.leaf()) return lookup(a.root, y);
            i = a.child[a.side(x)];
        }
        return e();
    }
    S all_prod() const {
        return empty() ? e() : cols_[rows_[root_ - 1].root - 1].product;
    }
    S prod(Coord xl, Coord xr, Coord yl, Coord yr) const {
        assert(xl_ <= xl && xl <= xr && xr <= xr_ && yl_ <= yl && yl <= yr && yr <= yr_);
        S acc = e();
        if (root_ && xl < xr && yl < yr) fold_x(root_, xl, xr, yl, yr, acc);
        return acc;
    }
};

#endif // DynamicSegtree2D_HPP
