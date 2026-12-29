#ifndef LinkCutTree_HPP
#define LinkCutTree_HPP

#include <algorithm>
#include <array>
#include <cassert>
#include <cstddef>
#include <limits>
#include <memory>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>
#include "../Others/Monoid.hpp"

namespace link_cut_tree_detail {
template<class T, bool Enabled>
struct Aggregate {
    T value, forward;
    explicit Aggregate(const T& x) : value(x), forward(x) {}
};
template<class T>
struct Aggregate<T, false> {
    explicit Aggregate(const T&) {}
};
template<class T, bool Enabled>
struct Reverse {
    T backward;
    explicit Reverse(const T& x) : backward(x) {}
};
template<class T>
struct Reverse<T, false> {
    explicit Reverse(const T&) {}
};
template<class T, auto e, bool Enabled>
struct Branches {
    T side = e(), off_path = e();
};
template<class T, auto e>
struct Branches<T, e, false> {};
template<class F, auto id>
struct Lazy {
    F tag = id();
    bool pending = false;
};
template<auto id>
struct Lazy<void, id> {};
// 変化する部分がパスなら、連続した頂点を葉に詰めた平衡木で管理する。
// 子への参照は 2 * 節点番号 + 向き。反転は参照の最下位ビットを変えるだけ。
template<class S, auto op, auto e, bool Commutative>
class Path {
    static constexpr int width = Commutative ? 64 : 16;
    static constexpr int tolerance = 5;
    static auto unit() {
        if constexpr (Commutative) return std::array<S, 1>{S(e())};
        else return std::array<S, 2>{S(e()), S(e())};
    }
    struct Node {
        int c[2] = {};
        // 4 * 親番号 + 2 * 子の側 + 反転ビット
        unsigned parent = 0;
        int h = 0;
        decltype(unit()) agg = unit();
    };
    struct Place { int leaf, index; };
    std::vector<Place> place;
    std::vector<S> a;
    std::vector<int> order;
    std::vector<Node> tree;

    int height(int ref) const { return tree[ref >> 1].h; }
    int child(int ref, int side) const {
        return tree[ref >> 1].c[side ^ (ref & 1)] ^ (ref & 1);
    }
    const S& prod(int ref) const { return tree[ref >> 1].agg[Commutative ? 0 : (ref & 1)]; }
    int alloc() {
        tree.emplace_back();
        return int(tree.size()) - 1;
    }
    void pull(int i) {
        Node& t = tree[i];
        int l = t.c[0], r = t.c[1];
        t.agg[0] = op(prod(l), prod(r));
        if constexpr (!Commutative) t.agg[1] = op(prod(r ^ 1), prod(l ^ 1));
    }
    int branch(int l, int r, int i) {
        Node& t = tree[i];
        t.c[0] = l;
        t.c[1] = r;
        tree[l >> 1].parent = 4u * i + (l & 1);
        tree[r >> 1].parent = 4u * i + 2 + (r & 1);
        t.h = std::max(height(l), height(r)) + 1;
        pull(i);
        return 2 * i;
    }
    S range(int l, int r) const {
        S res = a[l];
        if (l <= r) {
            while (l != r) res = op(res, a[++l]);
        } else {
            while (l != r) res = op(res, a[--l]);
        }
        return res;
    }
    void refresh(int i) {
        Node& t = tree[i];
        if constexpr (Commutative) {
            t.agg[0] = range(t.c[0], t.c[1]);
        } else {
            int j = t.c[0];
            S f = a[j], b = f;
            while (j != t.c[1]) {
                const S& v = a[++j];
                f = op(f, v);
                b = op(v, b);
            }
            t.agg[0] = std::move(f);
            t.agg[1] = std::move(b);
        }
    }
    int leaf(int l, int r) {
        int i = alloc();
        Node& t = tree[i];
        t.h = 0;
        t.c[0] = l;
        t.c[1] = r;
        for (int j = l; j <= r; ++j) place[order[j]] = {i, j};
        refresh(i);
        return 2 * i;
    }
    int build(int l, int r) {
        if (r - l <= width) return leaf(l, r-1);
        int m = l + (r-l)/2;
        int a = build(l, m), b = build(m, r);
        return branch(a, b, alloc());
    }

    // 左が高い場合のみ実装し、右が高い場合は全体を反転して扱う。
    // 分割で外れた内部節点 i を連結先で再利用する。
    int concat(int l, int r, int i) {
        int d = height(l) - height(r);
        if (d > tolerance) return append(l, r, i);
        if (d < -tolerance) return append(r ^ 1, l ^ 1, i) ^ 1;
        return branch(l, r, i);
    }
    int append(int l, int r, int i) {
        int a = child(l, 0), b = child(l, 1);
        int z = height(b) - height(r) > tolerance ? append(b, r, i) : branch(b, r, i);
        if (height(z) <= height(a) + tolerance) return branch(a, z, l >> 1);
        int u = child(z, 0), v = child(z, 1);
        if (height(u) <= height(v)) return branch(branch(a, u, l >> 1), v, z >> 1);
        int s = child(u, 0), t = child(u, 1);
        int x = branch(a, s, l >> 1), y = branch(t, v, z >> 1);
        return branch(x, y, u >> 1);
    }
    // 高さが tolerance + 1 増えるごとに必要な葉数は少なくとも倍になる。
    struct Trail {
        static constexpr int capacity = (tolerance+1) * std::numeric_limits<unsigned>::digits;
        unsigned edge[capacity];
        int n = 0;
    };
    // 共通祖先から端点までの兄弟を、それぞれ経路に現れる順序で集める。
    template<bool Rev>
    int gather(Place p, const Trail& path, int* keep, int& count) const {
        unsigned top = path.edge[path.n-1];
        int dir = (top ^ (top >> 1)) & 1;
        for (int k = path.n-2; k >= 0; --k) {
            unsigned u = path.edge[k];
            int side = (u >> 1) & 1;
            keep[count] = tree[u >> 2].c[side ^ 1] ^ dir ^ int(Rev);
            count += side == dir;
            dir ^= u & 1;
        }
        return tree[p.leaf].c[dir ^ 1];
    }
    template<bool Rev>
    S fold(Place p, const Trail& path) const {
        unsigned top = path.edge[path.n-1];
        int dir = (top ^ (top >> 1)) & 1;
        S s = e();
        int keep[Commutative ? 1 : Trail::capacity];
        int count = 0;
        for (int k = path.n-2; k >= 0; --k) {
            unsigned u = path.edge[k];
            int side = (u >> 1) & 1;
            int other = tree[u >> 2].c[side ^ 1] ^ dir ^ int(Rev);
            if constexpr (Commutative) {
                // 範囲外の兄弟は単位元を持つ番兵 (参照 0) に置き換える。
                other &= -int(side == dir);
                if constexpr (Rev) s = op(s, prod(other));
                else s = op(prod(other), s);
            } else {
                // 非可換な積では区間内の兄弟だけを残し、積の回数を減らす。
                keep[count] = other;
                count += side == dir;
            }
            dir ^= u & 1;
        }
        if constexpr (!Commutative) {
            for (int k = 0; k < count; ++k) {
                if constexpr (Rev) s = op(s, prod(keep[k]));
                else s = op(prod(keep[k]), s);
            }
        }
        int tip = tree[p.leaf].c[dir ^ 1];
        if constexpr (Rev) return op(s, range(tip, p.index));
        else return op(range(p.index, tip), s);
    }
public:
    Path() = default;
    Path(std::vector<int> seq, const std::vector<S>& values, int changes)
        : place(values.size()), order(std::move(seq)) {
        int n = int(order.size());
        a.reserve(n);
        for (int v : order) a.push_back(values[v]);
        tree.reserve(2 * std::min<std::size_t>(n, 2 * order.size() / width + changes + 2) + 1);
        tree.emplace_back();
        int root = build(0, n);
        tree[root >> 1].parent = 0;
    }
    // 端に固定の枝を昇格させる。累積で頂点数を超える再配置は行わない。
    bool extend(int* ends, int side, const int* branch, int k, const std::vector<S>& values) {
        if (order.size() + k > place.size()) return false;
        int i = place[ends[side]].leaf;
        while (tree[i].parent) i = tree[i].parent >> 2;
        int start = int(order.size());
        while (k) {
            int v = branch[--k];
            order.push_back(v);
            a.push_back(values[v]);
        }
        int right = leaf(start, int(order.size())-1);
        int root = concat(2*i + (side ^ 1), right, alloc());
        tree[root >> 1].parent = 0;
        int far = ends[side ^ 1];
        ends[root & 1] = far;
        ends[(root & 1) ^ 1] = order.back();
        return true;
    }
    // 葉の中での向き d にある隣接点。葉をまたぐ場合は最初の兄弟の近い端へ降りる。
    int neighbor(int v, int d) const {
        auto [i, index] = place[v];
        if (index != tree[i].c[d]) return order[index+2*d-1];
        while (unsigned edge = tree[i].parent) {
            d ^= edge & 1;
            i = edge >> 2;
            if (d == int((edge >> 1) & 1)) continue;
            int x = tree[i].c[d];
            while (height(x)) x = child(x, d ^ 1);
            return order[tree[x >> 1].c[d ^ 1 ^ (x & 1)]];
        }
        return -1;
    }
    bool adjacent(int u, int v) const {
        auto p = place[u], q = place[v];
        if (!p.leaf || !q.leaf) return false;
        if (p.leaf == q.leaf) return p.index == q.index+1 || q.index == p.index+1;
        return (tree[p.leaf].c[0] == p.index && neighbor(u, 0) == v)
            || (tree[p.leaf].c[1] == p.index && neighbor(u, 1) == v);
    }
    // 通常の補助木へ移るときだけ経路上の全辺を復元する。
    void append_edges(std::vector<std::pair<int, int>>& out, int start) const {
        int i = place[start].leaf;
        while (tree[i].parent) i = tree[i].parent >> 2;
        int prev = -1;
        auto visit = [&](auto&& self, int x) -> void {
            if (height(x)) {
                self(self, child(x, 0));
                self(self, child(x, 1));
                return;
            }
            const auto& c = tree[x >> 1].c;
            for (int j = c[x & 1]; ; j += (x & 1) ? -1 : 1) {
                if (prev >= 0) out.emplace_back(prev, order[j]);
                prev = order[j];
                if (j == c[1 ^ (x & 1)]) break;
            }
        };
        visit(visit, 2*i);
    }
    void drop(int v) { place[v].leaf = 0; }
    bool on_path(int v) const { return place[v].leaf != 0; }
    void warm(int v) const {
#if defined(__GNUC__) || defined(__clang__)
        __builtin_prefetch(&place[v]);
#else
        (void)v;
#endif
    }
    void touch(int v) const {
#if defined(__GNUC__) || defined(__clang__)
        auto x = place[v];
        __builtin_prefetch(&tree[x.leaf]);
        if constexpr (!std::is_same_v<S, bool>) __builtin_prefetch(std::addressof(a[x.index]));
#else
        (void)v;
#endif
    }
    void set(int v, const S& value) {
        touch(v);
        auto [i, p] = place[v];
        if constexpr (Commutative && std::is_integral_v<S> && !std::is_same_v<S, bool>
                      && std::is_same_v<decltype(op), S(*)(S, S)>) {
            // 整数和なら差分を加えるだけで済み、兄弟の集計を読む必要がない。
            // 代入前後の差が S の範囲を超えても安全なように符号なしで計算する。
            if (op == &monoid::Sum<S>::op) {
                using U = std::make_unsigned_t<decltype(+value)>;
                U delta = U(value) - U(a[p]);
                a[p] = value;
                do {
                    S& sum = tree[i].agg[0];
                    U next = U(sum) + delta;
                    if constexpr (std::is_unsigned_v<S>) sum = S(next);
                    else sum = next <= U(std::numeric_limits<S>::max()) ? S(next) : S(-1 - S(~next));
                    i = tree[i].parent >> 2;
                } while (i);
                return;
            }
        }
        a[p] = value;
        refresh(i);
        while ((i = tree[i].parent >> 2)) pull(i);
    }
    S query(int u, int v) const {
        touch(u); touch(v);
        auto x = place[u], y = place[v];
        if (x.leaf == y.leaf) return range(x.index, y.index);
        Trail l, r;
        unsigned a = tree[x.leaf].parent, b = tree[y.leaf].parent;
        while (a && b) {
            l.edge[l.n++] = a;
            r.edge[r.n++] = b;
            a = tree[a >> 2].parent;
            b = tree[b >> 2].parent;
        }
        while (a) { l.edge[l.n++] = a; a = tree[a >> 2].parent; }
        while (b) { r.edge[r.n++] = b; b = tree[b >> 2].parent; }
        // 両端からの親辺が最初に異なる節点が共通祖先。
        while (l.edge[l.n-1] == r.edge[r.n-1]) { --l.n; --r.n; }
        if constexpr (Commutative) return op(fold<false>(x, l), fold<true>(y, r));
        else {
            int left[Trail::capacity], right[Trail::capacity];
            int i = 0, j = 0;
            int p = gather<false>(x, l, left, i), q = gather<true>(y, r, right, j);
            S first = range(x.index, p), last = range(q, y.index);
            while (i && j) {
                first = op(first, prod(left[--i]));
                last = op(prod(right[--j]), last);
            }
            while (i) first = op(first, prod(left[--i]));
            while (j) last = op(prod(right[--j]), last);
            return op(first, last);
        }
    }
    S all_prod(int v) const {
        static_assert(Commutative);
        int i = place[v].leaf;
        while (tree[i].parent) i = tree[i].parent >> 2;
        return tree[i].agg[0];
    }
    // 経路上で隣接する p, v の間を切ったときの v 側。可換な積専用。
    S side_prod(int p, int v) const {
        static_assert(Commutative);
        touch(v); touch(p);
        auto x = place[v], y = place[p];
        int d = 0;
        if (x.leaf == y.leaf) d = x.index > y.index;
        else if (tree[x.leaf].c[0] != tree[x.leaf].c[1]) d = x.index == tree[x.leaf].c[0];
        else {
            int a = x.leaf, b = y.leaf;
            for (;;) {
                unsigned edge = tree[a].parent;
                int pa = edge >> 2, pb = tree[b].parent >> 2;
                if (pa == pb) {
                    d ^= ((edge >> 1) ^ edge) & 1;
                    break;
                }
                if (tree[pa].h < tree[pb].h) {
                    d ^= edge & 1;
                    a = pa;
                } else b = pb;
            }
        }
        int i = x.leaf;
        S s = range(x.index, tree[i].c[d]);
        while (unsigned edge = tree[i].parent) {
            d ^= edge & 1;
            i = edge >> 2;
            int other = tree[i].c[d];
            other &= -int(d != int((edge >> 1) & 1));
            s = op(s, prod(other));
        }
        return s;
    }
    // ends を渡すときは両端を更新し、x が属していた側の切断点を返す。
    // w < 0 のときは u 側を経路から取り除き、v を新しい端点にする。
    int replace(int u, int v, int w, int x, int* ends = nullptr) {
        if ((w == u && x == v) || (w == v && x == u)) return x;
        auto p = place[u], q = place[v];
        int i, l, r;
        bool swap_ends;
        if (p.leaf == q.leaf) {
            i = p.leaf;
            int m = std::max(p.index, q.index);
            int low = tree[i].c[0], high = tree[i].c[1];
            l = leaf(low, m-1);
            r = leaf(m, high);
            swap_ends = p.index > q.index;
        } else {
            // 隣り合う葉の共通祖先は近いことが多い。親の高さを比べて昇る。
            int a = p.leaf, b = q.leaf;
            for (;;) {
                int pa = tree[a].parent >> 2, pb = tree[b].parent >> 2;
                if (pa == pb) { i = pa; break; }
                if (tree[pa].h < tree[pb].h) a = pa;
                else b = pb;
            }
            l = tree[i].c[0];
            r = tree[i].c[1];
            swap_ends = (r >> 1) == a;
        }
        // part[0] は外側から u へ、part[1] は外側から v へ向けた列。
        int part[2];
        int dir = swap_ends;
        part[dir] = l;
        part[dir ^ 1] = r ^ 1;
        while (unsigned edge = tree[i].parent) {
            int j = edge >> 2;
            int side = 1 ^ ((edge >> 1) & 1);
            dir ^= edge & 1;
            int k = side ^ dir;
            part[k] = concat(tree[j].c[side] ^ side, part[k], i);
            i = j;
        }
        int root = w < 0 ? part[1] :
            concat(part[0] ^ (u != w && u != x), part[1] ^ (v == w || v == x), i);
        tree[root >> 1].parent = 0;
        if (!ends) return 0;
        int a = ends[dir], b = ends[dir ^ 1];
        ends[root & 1] = w < 0 ? b : (u == w || u == x ? a : u);
        ends[(root & 1) ^ 1] = w < 0 ? v : (v == w || v == x ? b : v);
        return x == u || x == a ? u : v;
    }
};

// 初期状態が 1 本の木なら、短い親列と長い 1 本の経路で管理を始める。
// 使う情報は今までに渡された辺と操作だけ。対応範囲を外れたら通常の補助木に戻す。
template<class S, auto op, auto e, bool Commutative, auto inverse>
struct CompactTree {
    static constexpr bool group = !std::is_same_v<decltype(inverse), std::nullptr_t>;
    static constexpr int limit = 512;
    std::vector<S> value, part;
    // parent は通常の親、-1 は根、-2 は平衡木上。
    std::vector<int> parent;
    Path<S, op, e, Commutative> path;
    int ends[2] = {-1, -1};
    int root = -1, center = -1;
    int cut_u = -1, cut_v = -1;
    bool spine() const { return ends[0] >= 0; }
    bool pending() const { return cut_u >= 0; }

    CompactTree(std::vector<S> values, const std::vector<std::pair<int, int>>& edges)
        : value(std::move(values)), parent(value.size(), -1) {
        int n = int(value.size());
        struct Vertex { int degree = 0, near = 0; };
        std::vector<Vertex> a(n);
        for (auto [u, v] : edges) {
            assert(0 <= u && u < n && 0 <= v && v < n);
            ++a[u].degree; ++a[v].degree;
            a[u].near ^= v; a[v].near ^= u;
        }
        // 削除順の添字で最後の子を記録して、直径を連続した配列から復元する。
        struct Leaf { int v, last; };
        std::vector<Leaf> leaves;
        leaves.reserve(n);
        for (int i = 0; i < n; ++i) if (a[i].degree == 1) leaves.push_back({i, -1});
        for (std::size_t i = 0; i < leaves.size(); ++i) {
            int x = leaves[i].v;
            if (!a[x].degree) continue;
            int y = parent[x] = a[x].near;
            a[y].near ^= x;
            if (--a[y].degree == 1) leaves.push_back({y, int(i)});
        }
        if (int(leaves.size()) != n) throw std::invalid_argument("LinkCutTree: cycle");
        root = center = leaves.back().v;
        // 最後に残った辺の両側で、最後にはがれた子をたどると直径が得られる。
        int l = n-2, r = n-1;
        std::vector<int> line;
        std::vector<int> other;
        line.reserve(n);
        other.reserve(n / 2 + 1);
        while (l >= 0 && r >= 0) {
            line.push_back(leaves[l].v);
            other.push_back(leaves[r].v);
            l = leaves[l].last;
            r = leaves[r].last;
        }
        for (; l >= 0; l = leaves[l].last) line.push_back(leaves[l].v);
        for (; r >= 0; r = leaves[r].last) other.push_back(leaves[r].v);
        std::reverse(line.begin(), line.end());
        line.insert(line.end(), other.begin(), other.end());
        if (line.size() >= value.size()/2) {
            ends[0] = line.front();
            ends[1] = line.back();
            for (int x : line) parent[x] = -2;
        }
        if constexpr (group) {
            part.reserve(value.size()+1);
            part = value;
            for (auto [x, last] : leaves) {
                int p = parent[x];
                if (p >= 0) part[p] = op(part[p], part[x]);
            }
            if (!spine()) {
                dirty.resize(n);
                part.push_back(part[center]);
            }
        }
        if (spine()) path = Path<S, op, e, Commutative>(std::move(line), group ? part : value, n);
    }
    bool adjacent(int u, int v) const {
        return parent[u] == v || parent[v] == u || (spine() && path.adjacent(u, v));
    }
    // 切断は即時に論理状態へ反映する。次が再連結なら 2 操作の構造変更をまとめる。
    template<bool Known = false>
    bool cut(int u, int v) {
        if (pending()) return false;
        if (spine()) {
            path.warm(v);
            if constexpr (Known) {
                if (!path.on_path(u) || !path.on_path(v)) return false;
            } else if (!path.adjacent(u, v)) return false;
            path.touch(u);
            path.touch(v);
        } else if (parent[u] != v && parent[v] != u) return false;
        cut_u = u;
        cut_v = v;
        return true;
    }

    // 経路の端に短い枝が残った場合、その枝を経路から降ろす。
    bool trim(int v) {
        if (v == cut_u || v == cut_v || v == ends[0] || v == ends[1]) return true;
        for (int start : ends) {
            int x = start, prev = -1, branch[16];
            for (int i = 0; i < 16 && x >= 0 && x != cut_u && x != cut_v; ++i) {
                branch[i] = x;
                int y = path.neighbor(x, 0);
                if (y == prev) y = path.neighbor(x, 1);
                if (y == v) {
                    path.replace(x, y, -1, -1, ends);
                    for (int j = 0; j <= i; ++j) {
                        int z = branch[j], w = parent[z] = j == i ? v : branch[j+1];
                        if constexpr (group) part[w] = op(part[w], part[z]);
                        path.drop(z);
                    }
                    if constexpr (group) path.set(v, part[v]);
                    return true;
                }
                prev = x;
                x = y;
            }
        }
        return false;
    }
    // 付け替え先が端の枝なら、分岐点まで縮めて新しい端まで伸ばす。
    bool prepare_end(int v) {
        if (v == cut_u || v == cut_v || v == ends[0] || v == ends[1]) return true;
        if (parent[v] == -2) return trim(v);
        int branch[16], k = 0;
        while (parent[v] >= 0) {
            if (k == 16) return false;
            branch[k++] = v;
            v = parent[v];
        }
        if (!trim(v) || (v != ends[0] && v != ends[1])) return false;
        int side = v == ends[1];
        if constexpr (group) {
            int z = v;
            for (int j = k; j; ) {
                int y = branch[--j];
                part[z] = op(part[z], inverse(part[y]));
                z = y;
            }
            path.set(v, part[v]);
        }
        if (!path.extend(ends, side, branch, k, group ? part : value)) return false;
        while (k) {
            int y = branch[--k];
            parent[y] = -2;
        }
        return true;
    }
    // 直径が短い木の群演算用。part[x] は x 自身と、下のリストにない子の部分木の積。
    // リストの先頭の prev は親。未集計の辺は必ず中心まで連続し、全体の積は part.back()。
    struct Changes { int first = -1, prev = -1, next = -1; };
    std::vector<Changes> dirty;
    void insert(int x, int p) {
        int y = dirty[p].first;
        dirty[x].prev = p;
        dirty[x].next = y;
        if (y != -1) dirty[y].prev = x;
        dirty[p].first = x;
    }
    void erase(int x) {
        int p = dirty[x].prev, y = dirty[x].next;
        if (p == parent[x]) dirty[p].first = y;
        else dirty[p].next = y;
        if (y != -1) dirty[y].prev = p;
        dirty[x].prev = -1;
    }
    // 更新前の寄与を親から外す。既に外した辺に達したら、それより上には触れない。
    bool mark(int x) {
        if (x == center || dirty[x].prev != -1) return true;
        int p = parent[x];
        S child = part[x];
        insert(x, p);
        for (int k = 1; p != center && dirty[p].prev == -1; ++k) {
            if (k == limit) return false;
            S s = part[p];
            part[p] = op(s, inverse(child));
            child = s;
            x = p;
            p = parent[x];
            insert(x, p);
        }
        part[p] = op(part[p], inverse(child));
        return true;
    }
    // x 以下の未集計の辺を全て戻す。1 辺につき、外してから戻すまでに 1 回だけ訪れる。
    S collect(int x) {
        int y = x;
        for (;;) {
            if (dirty[y].first != -1) {
                y = dirty[y].first;
            } else {
                if (y == x) return part[x];
                int p = parent[y];
                // 兄弟は全てこの呼び出しで外すため、途中では次の兄弟の prev は使わない。
                dirty[p].first = dirty[y].next;
                dirty[y].prev = -1;
                part[p] = op(part[p], part[y]);
                y = p;
            }
        }
    }
    bool join(int x, int y) {
        int u = cut_u, v = cut_v;
        if (spine()) {
            if (!prepare_end(x) || !prepare_end(y)) return false;
            root = path.replace(u, v, x, y, ends);
        } else {
            // u を切り離した部分木の根、x をその中の新しい端点にそろえる。
            if (parent[v] == u) std::swap(u, v);
            int i = x, j = y;
            for (int k = 0; i >= 0 && j >= 0 && i != u && j != u; ++k) {
                if (k == limit) return false;
                i = parent[i]; j = parent[j];
            }
            bool swap = i < 0 || j == u;
            if (swap) std::swap(x, y);
            int route[limit], k = 0;
            for (int z = x; z != u; z = parent[z]) {
                if (k == limit) return false;
                route[k++] = z;
            }
            if constexpr (group) {
                if (!mark(x) || !mark(y)) return false;
            }
            root = swap ? u : v;
            for (int h = 0; h <= k; ++h) {
                int z = h == k ? u : route[h];
                if constexpr (group) {
                    erase(z);
                    insert(z, y);
                }
                parent[z] = y;
                y = z;
            }
        }
        cut_u = -1;
        return true;
    }
    bool set(int x, const S& s) {
        if (pending()) return false;
        if constexpr (group) {
            if (!spine()) {
                if (!mark(x)) return false;
                S neg = inverse(value[x]);
                part[x] = op(op(part[x], neg), s);
                part.back() = op(op(part.back(), neg), s);
                value[x] = s;
                return true;
            }
            int v = x;
            S neg = inverse(value[x]);
            for (int k = 0; parent[v] >= 0; ++k) {
                if (k == limit) return false;
                part[v] = op(op(part[v], neg), s);
                v = parent[v];
            }
            part[v] = op(op(part[v], neg), s);
            path.set(v, part[v]);
        } else if (spine() && path.on_path(x)) path.set(x, s);
        value[x] = s;
        return true;
    }
    // 端点から経路または根までの短い列を調べる。
    bool query(int u, int v, S& result) const {
        if (pending() || (group && spine())) return false;
        if (spine() && path.on_path(u) && path.on_path(v)) {
            result = path.query(u, v);
            return true;
        }
        int a[limit], b[limit], i = 0, j = 0;
        while (parent[u] >= 0 && parent[v] >= 0 && i < limit) {
            a[i++] = u; u = parent[u];
            b[j++] = v; v = parent[v];
        }
        while (parent[u] >= 0 && i < limit) { a[i++] = u; u = parent[u]; }
        while (parent[v] >= 0 && j < limit) { b[j++] = v; v = parent[v]; }
        if (parent[u] >= 0 || parent[v] >= 0) return false;
        if (u == v) {
            while (i && j && a[i-1] == b[j-1]) { u = a[--i]; --j; }
            result = value[u];
        } else result = path.query(u, v);
        while (i) result = op(value[a[--i]], result);
        while (j) result = op(result, value[b[--j]]);
        return true;
    }
    S component() const {
        return spine() ? path.all_prod(ends[0]) : part.back();
    }
    S side(int p, int v) {
        if (spine() && path.on_path(p) && path.on_path(v)) {
            assert(path.adjacent(p, v));
            return path.side_prod(p, v);
        }
        if (parent[v] == p) return spine() ? part[v] : collect(v);
        assert(parent[p] == v);
        return op(component(), inverse(spine() ? part[p] : collect(p)));
    }
    std::vector<std::pair<int, int>> edges() const {
        std::vector<std::pair<int, int>> result;
        result.reserve(value.size()-1);
        for (int i = 0; i < int(value.size()); ++i) {
            if (parent[i] >= 0) result.emplace_back(i, parent[i]);
        }
        if (spine()) path.append_edges(result, ends[0]);
        return result;
    }
};
} // namespace link_cut_tree_detail

// 動的な森。頂点の積は u から v の順で両端を含む。
// 作用は経路上の各頂点に一様に適用し、composition(f, g) は g の後に f。
// Abel 群のときに限り inverse を指定して部分木の積も管理できる。
template<class S = void, auto op = nullptr, auto e = nullptr,
         class F = void, auto mapping = nullptr, auto composition = nullptr,
         auto id = nullptr, bool Commutative = false, auto inverse = nullptr>
class LinkCutTree {
    static constexpr bool weighted = !std::is_void_v<S>;
    static constexpr bool ordered = weighted && !Commutative;
    static constexpr bool lazy = !std::is_void_v<F>;
    static constexpr bool group = !std::is_same_v<decltype(inverse), std::nullptr_t>;
    static_assert(!group || (weighted && Commutative), "subtree products need an Abelian group");
    static_assert(!lazy || weighted, "path updates need vertex values");

    struct Empty {};
    using Value = std::conditional_t<weighted, S, Empty>;
    using Action = std::conditional_t<lazy, F, Empty>;
    using Aggregate = link_cut_tree_detail::Aggregate<Value, weighted>;
    using Reverse = link_cut_tree_detail::Reverse<Value, ordered>;
    using Branches = link_cut_tree_detail::Branches<Value, e, group>;
    using Lazy = link_cut_tree_detail::Lazy<F, id>;

    struct Node : Aggregate, Reverse, Branches, Lazy {
        // 正の親は補助木内、負の親は補助木間の辺。len の最上位ビットが反転フラグ。
        int ch[2] = {}, p = 0;
        unsigned len = 1;
        explicit Node(const Value& x) : Aggregate(x), Reverse(x) {}
    };
    std::vector<Node> t; // 0 は空、頂点 v の内部番号は v + 1

    static constexpr bool adaptive = weighted && !lazy;
    using Compact = std::conditional_t<adaptive,
        link_cut_tree_detail::CompactTree<Value, op, e, Commutative, inverse>, Empty>;
    // 使用中のみ 1 要素。通常の森のメモリを抑え、コピー時は独立に複製する。
    std::vector<Compact> compact;

    // 一度だけ現在の辺と値から補助木を作り、根と切断済みの辺を復元する。
    void expand() {
        if constexpr (adaptive) {
            if (compact.empty()) return;
            const auto& a = compact.front();
            LinkCutTree normal(a.value);
            normal.build_forest(a.edges());
            if (a.pending()) {
                [[maybe_unused]] bool ok = normal.cut(a.cut_u, a.cut_v);
                assert(ok);
            } else normal.make_root(a.root);
            t.swap(normal.t);
            compact.clear();
        }
    }
    static bool can_start_compact(std::size_t n, std::size_t m) {
        return n >= 128 && n <= std::size_t(std::numeric_limits<int>::max()/4) && m == n-1;
    }
    static Value identity() {
        if constexpr (weighted) return e();
        else return {};
    }
    static std::size_t storage(std::size_t n) {
        if (n > std::size_t(std::numeric_limits<int>::max()))
            throw std::length_error("LinkCutTree size");
        return n + 1;
    }
    int index(int v) {
        expand();
        assert(0 <= v && v < size());
        return v + 1;
    }
    static constexpr unsigned reversed = 1u << std::numeric_limits<int>::digits;
    int length(int x) const { return int(t[x].len & ~reversed); }
    void pull(int x) {
        auto& a = t[x];
        int l = a.ch[0], r = a.ch[1];
        a.len = length(l) + 1 + length(r);
        if constexpr (weighted) {
            if constexpr (ordered) {
                // 関数合成などでは空の子との演算も高価。
                if (!l) {
                    a.forward = r ? op(a.value, t[r].forward) : a.value;
                    a.backward = r ? op(t[r].backward, a.value) : a.value;
                } else if (!r) {
                    a.forward = op(t[l].forward, a.value);
                    a.backward = op(a.value, t[l].backward);
                } else {
                    a.forward = op(op(t[l].forward, a.value), t[r].forward);
                    a.backward = op(op(t[r].backward, a.value), t[l].backward);
                }
            } else a.forward = op(op(t[l].forward, a.value), t[r].forward);
            if constexpr (group)
                a.off_path = op(op(t[l].off_path, a.side), t[r].off_path);
        }
    }
    auto total(int x) const {
        if constexpr (group) return op(t[x].forward, t[x].off_path);
        else return Empty{};
    }

    void flip(int x) {
        if (!x) return;
        auto& a = t[x];
        std::swap(a.ch[0], a.ch[1]);
        a.len ^= reversed;
        if constexpr (ordered) std::swap(a.forward, a.backward);
    }
    static Value mapped(const Action& f, const Value& x, int len) {
        if constexpr (std::is_invocable_v<decltype(mapping), const Action&, const Value&, int>)
            return mapping(f, x, len);
        else return mapping(f, x);
    }
    void apply_node(int x, const Action& f) {
        if (!x) return;
        auto& a = t[x];
        a.value = mapped(f, a.value, 1);
        if (length(x) == 1) {
            a.forward = a.value;
            if constexpr (ordered) a.backward = a.value;
            return;
        }
        a.forward = mapped(f, a.forward, length(x));
        if constexpr (ordered) a.backward = mapped(f, a.backward, length(x));
        if (a.pending) a.tag = composition(f, a.tag);
        else { a.tag = f; a.pending = true; }
    }
    void push(int x) {
        auto& a = t[x];
        if (a.len & reversed) {
            flip(a.ch[0]);
            flip(a.ch[1]);
            a.len ^= reversed;
        }
        if constexpr (lazy) {
            if (a.pending) {
                apply_node(a.ch[0], a.tag);
                apply_node(a.ch[1], a.tag);
                a.pending = false;
            }
        }
    }

    // 回転の前後で補助木全体の列は変わらない。
    void inherit(int x, int root) {
        t[x].len = t[root].len;
        if constexpr (weighted) t[x].forward = t[root].forward;
        if constexpr (ordered) t[x].backward = t[root].backward;
        if constexpr (group) t[x].off_path = t[root].off_path;
    }
    // x を p の上に回す。さらに上への接続は二重回転でも一度だけ行う。
    void lift(int x, int p, int d) {
        int b = t[x].ch[d ^ 1];
        t[p].ch[d] = b;
        t[b].p = p; // 番兵の親は読み出さない。
        t[x].ch[d ^ 1] = p;
        t[p].p = x;
        pull(p);
    }
    // 上位の未伝播の作用・反転は回転する部分木全体にかかるため、
    // 各回転に参加する最大 3 頂点だけを上から push すればよい。
    template<bool Finish = true>
    void splay(int x) {
        int p = t[x].p;
        if (p <= 0) {
            push(x);
            return;
        }
        do {
            int g = t[p].p;
            if (g <= 0) {
                push(p);
                push(x);
                if constexpr (Finish) inherit(x, p);
                lift(x, p, t[p].ch[1] == x);
                t[x].p = g;
                break;
            }
            int h = t[g].p;
#if defined(__GNUC__) || defined(__clang__)
            if (h > 0) __builtin_prefetch(&t[h], 1);
#endif
            push(g);
            push(p);
            push(x);
            if constexpr (lazy) inherit(x, g);
            else if constexpr (Finish) {
                if (h <= 0) inherit(x, g);
            }
            int d = t[p].ch[1] == x, b = t[g].ch[1] == p;
            if (d == b) {
                lift(p, g, b);
                lift(x, p, d);
            } else {
                lift(x, p, d);
                lift(x, g, b);
            }
            if (h > 0) {
                t[h].ch[t[h].ch[1] == g] = x;
            }
            p = t[x].p = h;
        } while (p > 0);
    }

    void detach_right(int y) {
        int r = t[y].ch[1];
        if (r) {
            t[r].p = -y;
            if constexpr (group) t[y].side = op(t[y].side, total(r));
            t[y].ch[1] = 0;
        }
    }

    // 根から x を 1 本にまとめる。直前に expose(u) した同じ木なら LCA を返す。
    int expose(int x) {
        if (!t[x].p && !t[x].ch[1]) {
            push(x);
            return x;
        }
        splay<group>(x);
        [[maybe_unused]] auto branch = total(x);
        detach_right(x);
        int last = x, p = 0;
        // 接続する補助木の根はすべて push 済みで、右の辺だけでつながる。
        // 最後の splay(x) の zig-zig を 2 頂点ずつその場で行い、再走査を省く。
        for (int y = -t[x].p; y; ) {
            splay<group>(y);
            int next = -t[y].p;
            if constexpr (group) {
                auto whole = total(y);
                t[y].side = op(t[y].side, inverse(branch));
                branch = std::move(whole);
            }
            detach_right(y);
            if (p) {
                lift(p, y, 1);
                lift(x, p, 1);
                p = 0;
            } else p = y;
            last = y;
            y = next;
        }
        if (p) lift(x, p, 1);
        t[x].p = 0;
        pull(x);
        return last;
    }
    void reroot(int x) {
        if (!t[x].p && !t[x].ch[0]) return;
        expose(x);
        flip(x);
    }
    void attach(int x, int y) {
        t[x].p = -y;
        if constexpr (group) {
            t[y].side = op(t[y].side, total(x));
            pull(y);
        }
    }
    bool path(int x, int y) {
        reroot(x);
        expose(y);
        return x == y || t[x].p != 0;
    }
    int checked_path(int u, int v) {
        int x = index(u), y = index(v);
        [[maybe_unused]] bool ok = path(x, y);
        assert(ok);
        return y;
    }
    void build_forest(const std::vector<std::pair<int, int>>& edges) {
        struct Adj { int degree = 0, neighbors = 0; };
        std::vector<Adj> a(t.size());
        for (auto [u, v] : edges) {
            int x = index(u), y = index(v);
            ++a[x].degree;
            ++a[y].degree;
            a[x].neighbors ^= y;
            a[y].neighbors ^= x;
        }
        std::vector<int> leaves;
        leaves.reserve(size());
        for (int i = 0; i < size(); ++i)
            if (a[i+1].degree == 1) leaves.push_back(i+1);
        std::size_t left = edges.size();
        for (std::size_t i = 0; i < leaves.size(); ++i) {
            int x = leaves[i];
            if (!a[x].degree) continue;
            int y = a[x].neighbors;
            t[x].p = -y;
            if constexpr (group) {
                t[y].side = op(t[y].side, total(x));
                t[y].off_path = t[y].side;
            }
            --left;
            a[y].neighbors ^= x;
            if (--a[y].degree == 1) leaves.push_back(y);
        }
        if (left) throw std::invalid_argument("LinkCutTree: cycle");
    }
    int select(int x, int k) {
        for (;;) {
            push(x);
            int l = length(t[x].ch[0]);
            if (k == l) break;
            if (k > l) {
                k -= l + 1;
                x = t[x].ch[1];
            } else x = t[x].ch[0];
        }
        splay(x);
        return x - 1;
    }
    template<class Values>
    void init_tree(Values&& values, const std::vector<std::pair<int, int>>& edges) {
        static_assert(weighted);
        if constexpr (adaptive) {
            if (can_start_compact(values.size(), edges.size())) {
                compact.emplace_back(std::forward<Values>(values), edges);
                return;
            }
        }
        LinkCutTree normal(values);
        t.swap(normal.t);
        build_forest(edges);
    }

public:
    explicit LinkCutTree(int n = 0) : t(storage(n), Node(identity())) { t[0].len = 0; }
    explicit LinkCutTree(const std::vector<Value>& values) {
        static_assert(weighted);
        t.reserve(storage(values.size()));
        t.emplace_back(identity());
        t[0].len = 0;
        for (const auto& x : values) t.emplace_back(x);
    }
    // 値付きの初期木では、作用がなければ短い親列と直径の管理から始める。
    LinkCutTree(const std::vector<Value>& values, const std::vector<std::pair<int, int>>& edges) {
        init_tree(values, edges);
    }
    LinkCutTree(std::vector<Value>&& values, const std::vector<std::pair<int, int>>& edges) {
        init_tree(std::move(values), edges);
    }
    LinkCutTree(int n, const std::vector<std::pair<int, int>>& edges) {
        if constexpr (adaptive) {
            if (can_start_compact(n, edges.size())) {
                compact.emplace_back(std::vector<Value>(n, identity()), edges);
                return;
            }
        }
        LinkCutTree normal(n);
        t.swap(normal.t);
        build_forest(edges);
    }
    int size() const {
        if constexpr (adaptive) if (!compact.empty()) return int(compact.front().value.size());
        return int(t.size() - 1);
    }

    void make_root(int v) {
        if constexpr (adaptive) if (!compact.empty() && !compact.front().pending()) {
            assert(0 <= v && v < size());
            compact.front().root = v;
            return;
        }
        reroot(index(v));
    }
    int root(int v) {
        if constexpr (adaptive) if (!compact.empty()) {
            assert(0 <= v && v < size());
            auto& a = compact.front();
            if (!a.pending()) return a.root;
        }
        int x = index(v);
        expose(x);
        return select(x, 0);
    }
    int depth(int v) {
        int x = index(v);
        expose(x);
        return length(x) - 1;
    }
    int parent(int v) {
        int x = index(v);
        expose(x);
        return t[x].ch[0] ? select(x, length(x) - 2) : -1;
    }
    int lca(int u, int v) {
        int x = index(u), y = index(v);
        if (x == y) return u;
        expose(x);
        int a = expose(y);
        return t[x].p ? a - 1 : -1;
    }
    bool connected(int u, int v) {
        if constexpr (adaptive) if (!compact.empty() && !compact.front().pending()) {
            assert(0 <= u && u < size() && 0 <= v && v < size());
            return true;
        }
        return lca(u, v) != -1;
    }

    // u の木を v の下につなぐ。失敗時には根も変えない。
    bool link(int u, int v) {
        if constexpr (adaptive) if (!compact.empty() && !compact.front().pending()) {
            assert(0 <= u && u < size() && 0 <= v && v < size());
            return false;
        }
        int x = index(u), y = index(v);
        if (x == y) return false;
        expose(x);
        expose(y);
        if (t[x].p) return false;
        flip(x);
        attach(x, y);
        return true;
    }
    // u, v が異なる木に属することが既知の場合のみ。
    void link_unchecked(int u, int v) {
        if constexpr (adaptive) if (!compact.empty()) {
            assert(0 <= u && u < size() && 0 <= v && v < size());
            auto& a = compact.front();
            if (a.pending() && a.join(u, v)) return;
        }
        int x = index(u), y = index(v);
        reroot(x);
        if constexpr (group) expose(y);
        attach(x, y);
    }
    // u, v が隣接していることが既知の場合のみ。切断後の根は cut と同じ。
    void cut_unchecked(int u, int v) {
        if constexpr (adaptive) if (!compact.empty()) {
            assert(0 <= u && u < size() && 0 <= v && v < size() && u != v);
            auto& a = compact.front();
            assert(a.pending() || a.adjacent(u, v));
            if (a.template cut<true>(u, v)) return;
        }
        [[maybe_unused]] bool ok = cut(u, v);
        assert(ok);
    }
    // 辺がなければ false。成功時は u, v が各成分の根になる。
    bool cut(int u, int v) {
        if constexpr (adaptive) if (!compact.empty()) {
            assert(0 <= u && u < size() && 0 <= v && v < size());
            auto& a = compact.front();
            if (u == v) return false;
            if (a.cut(u, v)) return true;
        }
        int x = index(u), y = index(v);
        if (x == y) return false;
        reroot(x);
        expose(y);
        if (t[y].ch[0] != x || t[x].ch[1]) return false;
        t[x].p = t[y].ch[0] = 0;
        pull(y);
        return true;
    }
    int dist(int u, int v) {
        int x = index(u), y = index(v);
        return path(x, y) ? length(y) - 1 : -1;
    }
    int jump(int u, int v, int k) {
        int x = index(u), y = index(v);
        if (!path(x, y) || k < 0 || k >= length(y)) return -1;
        return select(y, k);
    }

    Value get(int v) {
        static_assert(weighted);
        if constexpr (adaptive) if (!compact.empty()) {
            assert(0 <= v && v < size());
            auto& a = compact.front();
            return a.value[v];
        }
        int x = index(v);
        if constexpr (lazy) splay(x);
        return t[x].value;
    }
    void set(int v, const Value& value) {
        static_assert(weighted);
        if constexpr (adaptive) if (!compact.empty()) {
            assert(0 <= v && v < size());
            auto& a = compact.front();
            if (a.set(v, value)) return;
        }
        int x = index(v);
        // 補助木が浅ければ、構造を変えずに積を上書きする。
        // 仮想辺に積を持つ群や、遅延作用のある場合は従来通り伝播する。
        if constexpr (!lazy && !group) {
            t[x].value = value;
            int y = x;
            for (int k = 0; k < 48; ++k) {
                if constexpr (ordered) {
                    push(y);
                    pull(y);
                } else {
                    auto& a = t[y];
                    a.forward = op(op(t[a.ch[0]].forward, a.value), t[a.ch[1]].forward);
                }
                y = t[y].p;
                if (y <= 0) return;
            }
        }
        if constexpr (group) expose(x);
        else splay<false>(x);
        t[x].value = value;
        pull(x);
    }
    Value prod(int u, int v) {
        static_assert(weighted);
        if constexpr (adaptive) if (!compact.empty()) {
            assert(0 <= u && u < size() && 0 <= v && v < size());
            auto& a = compact.front();
            Value s = e();
            if (a.query(u, v, s)) { a.root = u; return s; }
        }
        return t[checked_path(u, v)].forward;
    }
    // 根を維持する経路積。LCA の手前で上昇を止め、両側の積を接続する。
    Value path_prod(int u, int v) {
        static_assert(weighted);
        if constexpr (adaptive) if (!compact.empty()) {
            assert(0 <= u && u < size() && 0 <= v && v < size());
            auto& a = compact.front();
            Value s = e();
            if (a.query(u, v, s)) return s;
        }
        int x = index(u), y = index(v);
        if constexpr (!lazy) {
            // 両端から補助木の親と仮想辺をたどり、共通の末尾を取り除く。
            // 長い場合は通常の expose に移り、直接探索を定数回に抑える。
            constexpr int cap = 64;
            int a[cap], b[cap];
            int i = 0, j = 0, l = x, r = y;
            auto up = [&](int z) { return t[z].p > 0 ? t[z].p : -t[z].p; };
            while (l && r && i < cap) {
                a[i++] = l;
                b[j++] = r;
                l = up(l);
                r = up(r);
            }
            while (l && i < cap) { a[i++] = l; l = up(l); }
            while (r && j < cap) { b[j++] = r; r = up(r); }
            if (!l && !r) {
                assert(a[i-1] == b[j-1]);
                do { --i; --j; } while (i && j && a[i-1] == b[j-1]);
                int w = a[i];
                // d は経路を w 側に延ばす子の向き。仮想辺の下では左端から入り、
                // 補助木内では各節点の反転フラグに従う。
                auto walk = [&](int* s, int k, bool back) -> Value {
                    Value acc = e();
                    bool d = k && ((t[w].ch[0] == s[k-1]) ^ bool(t[w].len & reversed));
                    while (k) {
                        int z = s[--k];
                        if (t[z].p < 0) d = false;
                        int r = t[z].ch[d];
                        d ^= bool(t[z].len & reversed);
                        if (k && s[k-1] == r) continue;
                        if (r) {
                            const Value* q = std::addressof(t[r].forward);
                            if constexpr (ordered) if (d == back) q = std::addressof(t[r].backward);
                            acc = back ? op(acc, *q) : op(*q, acc);
                        }
                        acc = back ? op(acc, t[z].value) : op(t[z].value, acc);
                    }
                    return acc;
                };
                return op(op(walk(a, i, false), t[w].value), walk(b, j, true));
            }
        }
        expose(x);
        splay(y);
        auto prefix = [&](int z) -> Value {
            int r = t[z].ch[1];
            if (!r) return t[z].value;
            if constexpr (ordered) return op(t[r].backward, t[z].value);
            else return op(t[r].forward, t[z].value);
        };
        if (!t[y].p) {
            assert(x == y || t[x].p);
            return prefix(y);
        }
        [[maybe_unused]] auto branch = total(y);
        detach_right(y);
        int p = 0;
        for (int z = -t[y].p; ; ) {
            splay(z);
            int next = -t[z].p;
            if (!next) {
                assert(x == z || t[x].p);
                if (p) lift(y, p, 1);
                // LCA では x 側の優先辺を残す。y 側の成分全体の積は変わらない。
                t[y].p = -z;
                pull(y);
                return op(prefix(z), t[y].forward);
            }
            if constexpr (group) {
                auto whole = total(z);
                t[z].side = op(t[z].side, inverse(branch));
                branch = std::move(whole);
            }
            detach_right(z);
            if (p) {
                lift(p, z, 1);
                lift(y, p, 1);
                p = 0;
            } else p = z;
            z = next;
        }
    }
    void apply(int u, int v, const Action& f) {
        static_assert(lazy);
        apply_node(checked_path(u, v), f);
    }
    Value subtree_prod(int r, int v) {
        static_assert(group);
        if constexpr (adaptive) if (!compact.empty() && !compact.front().pending()) {
            assert(0 <= r && r < size() && 0 <= v && v < size());
            auto& a = compact.front();
            if (r == v || a.adjacent(r, v)) {
                a.root = r;
                return r == v ? a.component() : a.side(r, v);
            }
        }
        int x = checked_path(r, v);
        return op(t[x].value, t[x].side);
    }
    // p と v は隣接。辺を除いた v 側の積を根を変えずに返す。
    Value edge_side_prod(int p, int v) {
        static_assert(group);
        if constexpr (adaptive) if (!compact.empty()) {
            assert(0 <= p && p < size() && 0 <= v && v < size());
            auto& a = compact.front();
            if (!a.pending()) return a.side(p, v);
        }
        int x = index(p), y = index(v);
        if constexpr (!lazy) {
            int a = x, b = y, u = 0, c = 0, budget = 64;
            // 隣接点なら片方の補助木の祖先、または仮想辺の親に他方がある。
            while (budget > 0) {
                --budget;
                int i = t[a].p, j = t[b].p;
                if (i == y || i == -y) { u = y; c = a; break; }
                if (j == x || j == -x) { u = x; c = b; break; }
                if (i <= 0 && j <= 0) break;
                if (i > 0) a = i;
                if (j > 0) b = j;
            }
            if (u) {
#ifndef NDEBUG
                // 反転を考慮し、c の補助木の u 寄りの端点がもう一方の頂点か検査する。
                bool side = t[c].p > 0 && ((t[u].ch[0] == c) ^ bool(t[u].len & reversed));
                int tip = c;
                while (t[tip].ch[side]) {
                    int next = t[tip].ch[side];
                    side ^= bool(t[tip].len & reversed);
                    tip = next;
                }
                assert(tip == (u == x ? y : x));
#endif
                int z = u;
                Value part = total(c);
                bool left = false;
                if (t[c].p > 0) {
                    left = t[u].ch[0] == c;
                    while (budget && t[z].p > 0) {
                        --budget;
                        int r = t[z].p;
                        left ^= bool(t[r].len & reversed);
                        if (t[r].ch[left] == z) {
                            auto center = op(t[r].side, t[r].value);
                            part = op(part, op(center, total(t[r].ch[!left])));
                        }
                        z = r;
                    }
                    // 補助木が根まで届けば、仮想辺を上る必要はない。
                    if (budget && !t[z].p) return u == x ? part : op(total(z), inverse(part));
                    if (budget && left) part = op(total(z), inverse(part));
                }
                if (budget && ((u == x) != left)) return part;
                while (budget && t[z].p) {
                    --budget;
                    int r = t[z].p;
                    z = r < 0 ? -r : r;
                }
                if (budget && !t[z].p) return op(total(z), inverse(part));
            }
        }
        expose(y);
        splay(x);
        if (t[x].p) {
            assert(t[x].p == -y && !t[x].ch[0]);
            return op(total(y), inverse(total(x)));
        }
        assert(t[x].ch[1] == y && !t[y].ch[0]);
        return total(y);
    }
    Value component_prod(int v) {
        static_assert(group);
        if constexpr (adaptive) if (!compact.empty()) {
            assert(0 <= v && v < size());
            auto& a = compact.front();
            if (!a.pending()) return a.component();
        }
        int x = index(v);
        expose(x);
        return total(x);
    }
};

template<class S, auto op, auto e, auto inverse>
using LinkCutTreeGroup = LinkCutTree<S, op, e, void, nullptr, nullptr, nullptr, true, inverse>;

template<class T>
using LinkCutTreeSum = LinkCutTree<T, monoid::Sum<T>::op, monoid::Sum<T>::e,
                                  void, nullptr, nullptr, nullptr, true>;

#endif // LinkCutTree_HPP
