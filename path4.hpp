#ifndef OfflineDynamicTreePath_HPP
#define OfflineDynamicTreePath_HPP

#include "LinkCutTree.hpp"
#include <algorithm>
#include <cassert>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <utility>
#include <vector>

// 木の辺交換と頂点の一点代入、両端を含む経路積をまとめて処理する。
template<class S, auto op, auto e, bool Commutative = false>
class OfflineDynamicTreePath {
    struct Event { int u, v, w, x; };
    std::vector<S> initial, updates;
    std::vector<std::pair<int, int>> edges;
    std::vector<Event> events;
    int queries = 0;

    // 変化する部分がパスなら、連続した頂点を葉に詰めた平衡木で管理する。
    // 子への参照は 2 * 節点番号 + 向き。反転は参照の最下位ビットを変えるだけ。
    class Path {
        static constexpr int width = Commutative ? 24 : 12;
        static constexpr int tolerance = 4;
        struct Node {
            int c[2] = {}, parent = 0, h = 0;
            S agg[Commutative ? 1 : 2] = {e()};
        };
        struct Place { int leaf, index; };
        std::vector<Place> place;
        std::vector<S> a;
        std::vector<int> order;
        std::vector<Node> tree;
        int spare = 0;
        int recycled = -1;
        int block() {
            if (recycled == -1) {
                int pos = int(a.size());
                a.resize(a.size()+width, e());
                order.resize(a.size());
                return pos;
            }
            int pos = recycled;
            recycled = order[pos];
            return pos;
        }
        void recycle(int pos) {
            order[pos] = recycled;
            recycled = pos;
        }

        int height(int ref) const { return tree[ref >> 1].h; }
        int child(int ref, int side) const {
            return tree[ref >> 1].c[side ^ (ref & 1)] ^ (ref & 1);
        }
        const S& prod(int ref) const { return tree[ref >> 1].agg[Commutative ? 0 : (ref & 1)]; }
        int alloc() {
            if (!spare) {
                tree.emplace_back();
                return int(tree.size()) - 1;
            }
            int i = spare;
            spare = tree[i].parent;
            return i;
        }
        void release(int i) {
            tree[i].parent = spare;
            spare = i;
        }
        void pull(int i) {
            Node& t = tree[i];
            int l = t.c[0], r = t.c[1];
            t.agg[0] = op(prod(l), prod(r));
            if constexpr (!Commutative) t.agg[1] = op(prod(r ^ 1), prod(l ^ 1));
        }
        int branch(int l, int r) {
            int i = alloc();
            Node& t = tree[i];
            t.c[0] = l;
            t.c[1] = r;
            tree[l >> 1].parent = tree[r >> 1].parent = i;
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
            t.agg[0] = range(t.c[0], t.c[1]);
            if constexpr (!Commutative) t.agg[1] = range(t.c[1], t.c[0]);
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
        int build(const std::vector<int>& seq, const std::vector<S>& values, int l, int r) {
            if (r-l <= width) {
                int p = block();
                for (int i = l; i < r; ++i) {
                    order[p+i-l] = seq[i];
                    a[p+i-l] = values[seq[i]];
                }
                return leaf(p, p+r-l-1);
            }
            int m = l + (r-l)/2;
            int a = build(seq, values, l, m), b = build(seq, values, m, r);
            return branch(a, b);
        }
        int combine(int l, int r) {
            int i = l >> 1, j = r >> 1;
            if (tree[i].h | tree[j].h) return branch(l, r);
            int nl = tree[i].c[1] - tree[i].c[0] + 1;
            int nr = tree[j].c[1] - tree[j].c[0] + 1;
            if (nl + nr > width) return branch(l, r);
            // 長い側の領域を残し、短い側だけを後ろに移動させる。
            if (nl < nr) return combine(r ^ 1, l ^ 1) ^ 1;
            int start = tree[i].c[0], right = tree[j].c[0];
            if (l & 1) {
                std::reverse(order.begin()+start, order.begin()+start+nl);
                std::reverse(a.begin()+start, a.begin()+start+nl);
                for (int z = start; z < start+nl; ++z) place[order[z]].index = z;
            }
            for (int z = 0; z < nr; ++z) {
                int p = right + ((r & 1) ? nr-1-z : z);
                int q = start+nl+z;
                a[q] = a[p];
                place[order[q] = order[p]] = {i,q};
            }
            tree[i].c[1] += nr;
            refresh(i);
            recycle(right);
            release(j);
            return i*2;
        }
        // 左が高い場合のみ実装し、右が高い場合は全体を反転して扱う。
        int concat(int l, int r) {
            int d = height(l) - height(r);
            if (d > tolerance) return append(l, r);
            if (d < -tolerance) return append(r ^ 1, l ^ 1) ^ 1;
            return combine(l, r);
        }
        int append(int l, int r) {
            int a = child(l, 0), b = child(l, 1);
            release(l >> 1);
            int z = height(b) - height(r) > tolerance ? append(b, r) : combine(b, r);
            if (height(z) <= height(a) + tolerance) return branch(a, z);
            int u = child(z, 0), v = child(z, 1);
            release(z >> 1);
            if (height(u) <= height(v)) return branch(branch(a, u), v);
            int s = child(u, 0), t = child(u, 1);
            release(u >> 1);
            int x = branch(a, s), y = branch(t, v);
            return branch(x, y);
        }
        // 二つの葉から共通祖先までの道。高さは最小葉数の漸化式から制限される。
        struct Trail {
            int node[(tolerance+1) * std::numeric_limits<unsigned>::digits];
            int n = 0;
        };
        int fork(int x, int y, Trail& l, Trail& r) const {
            while (x && y) {
                l.node[l.n++] = x;
                r.node[r.n++] = y;
                x = tree[x].parent;
                y = tree[y].parent;
            }
            while (x) { l.node[l.n++] = x; x = tree[x].parent; }
            while (y) { r.node[r.n++] = y; y = tree[y].parent; }
            while (l.node[l.n-1] == r.node[r.n-1]) { --l.n; --r.n; }
            return l.node[l.n];
        }
        // 葉の中の指定点から、共通祖先の直前までの積。
        S suffix(int pos, int ref, const Trail& path) const {
            S s = e();
            for (int k = path.n-2; k >= 0; --k) {
                int r = child(ref, 1);
                if ((r >> 1) == path.node[k]) ref = r;
                else {
                    s = op(prod(r), s);
                    ref = child(ref, 0);
                }
            }
            return op(range(pos, tree[ref >> 1].c[1 ^ (ref & 1)]), s);
        }
        S prefix(int pos, int ref, const Trail& path) const {
            S s = e();
            for (int k = path.n-2; k >= 0; --k) {
                int l = child(ref, 0);
                if ((l >> 1) == path.node[k]) ref = l;
                else {
                    s = op(s, prod(l));
                    ref = child(ref, 1);
                }
            }
            return op(s, range(tree[ref >> 1].c[ref & 1], pos));
        }
    public:
        Path(std::vector<int> seq, const std::vector<S>& values, int changes)
            : place(values.size()) {
            int n = int(seq.size());
            a.reserve(std::size_t(n)*4);
            order.reserve(std::size_t(n)*4);
            tree.reserve(2 * std::min<std::size_t>(n, 2*n/width + changes + 2) + 1);
            tree.emplace_back();
            int root = build(seq, values, 0, n);
            tree[root >> 1].parent = 0;
        }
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
            __builtin_prefetch(&a[x.index]);
#else
            (void)v;
#endif
        }
        void set(int v, const S& value) {
            auto [i, p] = place[v];
            a[p] = value;
            refresh(i);
            while ((i = tree[i].parent)) pull(i);
        }
        S query(int u, int v) const {
            auto x = place[u], y = place[v];
            if (x.leaf == y.leaf) return range(x.index, y.index);
            Trail l, r;
            int z = fork(x.leaf, y.leaf, l, r);
            int ref = 2*z + ((tree[z].c[1] >> 1) == l.node[l.n-1]);
            return op(suffix(x.index, child(ref, 0), l), prefix(y.index, child(ref, 1), r));
        }
        void replace(int u, int v, int w, int x) {
            if (w == u ? x == v : (w == v && x == u)) return;
            auto p = place[u], q = place[v];
            int i, l, r;
            bool swap_ends;
            if (p.leaf == q.leaf) {
                i = p.leaf;
                int m = std::max(p.index, q.index);
                int low = tree[i].c[0], high = tree[i].c[1];
                int new_start = block();
                for (int z = m; z <= high; ++z) {
                    a[new_start+z-m] = a[z];
                    order[new_start+z-m] = order[z];
                }
                l = leaf(low, m-1);
                r = leaf(new_start, new_start+high-m);
                swap_ends = p.index > q.index;
            } else {
                Trail a, b;
                i = fork(p.leaf, q.leaf, a, b);
                l = tree[i].c[0];
                r = tree[i].c[1];
                swap_ends = (r >> 1) == a.node[a.n-1];
            }
            // 根へ向かう間に切断位置の左右をそれぞれ結合する。
            while (int j = tree[i].parent) {
                int side = (tree[j].c[1] >> 1) == i;
                int sibling = tree[j].c[side ^ 1];
                if (tree[j].c[side] & 1) {
                    std::swap(l, r);
                    l ^= 1;
                    r ^= 1;
                    swap_ends = !swap_ends;
                }
                release(i);
                if (side) l = concat(sibling, l);
                else r = concat(r, sibling);
                i = j;
            }
            release(i);
            if (swap_ends) std::swap(u, v);
            int root = concat(l ^ ((u != w) & (u != x)), r ^ ((v != w) & (v != x)));
            tree[root >> 1].parent = 0;
        }
    };
    struct Layout {
        struct Vertex { int degree = 0, near = 0; };
        std::vector<Vertex> t;
        std::vector<int> par, depth;
        std::vector<int> line;
        int changes = 0;
        explicit Layout(const OfflineDynamicTreePath& owner)
            : t(owner.initial.size()), par(t.size(), -1), depth(t.size()) {
            for (auto [u, v] : owner.edges) {
                t[u].degree++;
                t[v].degree++;
                t[u].near ^= v;
                t[v].near ^= u;
            }
            int start = -1;
            for (const auto& q : owner.events) if (q.w >= 0) {
                par[q.u] = par[q.v] = par[q.w] = par[q.x] = -2;
                ++changes;
                start = q.u;
            }
            if (start == -1 && !par.empty()) par[0] = -2;
            // 一度も辺交換に関わらない葉を除き、固定された枝を残す。
            std::vector<int> queue;
            queue.reserve(t.size());
            for (int v = 0; v < int(t.size()); ++v)
                if (par[v] == -1 && t[v].degree == 1) queue.push_back(v);
            for (std::size_t j = 0; j < queue.size(); ++j) {
                int v = queue[j], p = t[v].near;
                par[v] = p;
                t[v].degree = 0;
                t[p].near ^= v;
                if (--t[p].degree == 1 && par[p] == -1) queue.push_back(p);
            }
            int end = -1;
            for (int v = 0; v < int(t.size()); ++v) {
                if (t[v].degree > 2) return;
                if (t[v].degree == 1) end = v;
            }
            if (end == -1) return;
            // XOR だけでは次数 2 の頂点の次は分からないので直前の頂点を使う。
            int prev = 0;
            line.reserve(t.size()-queue.size());
            for (int v = end;;) {
                line.push_back(v);
                if (v != end && t[v].degree == 1) break;
                int next = t[v].near ^ prev;
                prev = v;
                v = next;
            }
            for (const auto& q : owner.events) if (q.w >= 0) {
                --t[q.u].degree;
                --t[q.v].degree;
                if (++t[q.w].degree > 2 || ++t[q.x].degree > 2) {
                    line.clear();
                    return;
                }
            }
            for (int i = int(queue.size()); i-- > 0; ) {
                int v = queue[i];
                depth[v] = depth[par[v]] + 1;
            }
        }
    };
    void check([[maybe_unused]] int v) const { assert(0 <= v && v < int(initial.size())); }

    bool chain(const Layout& layout, std::vector<S>& values, std::vector<S>& out) const {
        Path path(layout.line, values, layout.changes);
        const auto& parent = layout.par;
        const auto& depth = layout.depth;
        std::int64_t budget = 32LL * (initial.size()+events.size());
        for (std::size_t i = 0; i < events.size(); ++i) {
            const auto& q = events[i];
            if (i+16 < events.size()) {
                const auto& f = events[i+16];
                path.warm(f.u);
                if (f.w != -1) path.warm(f.v);
            }
            if (i+6 < events.size()) {
                const auto& f = events[i+6];
                path.touch(f.u);
                if (f.w != -1) path.touch(f.v);
            }
            int u = q.u, v = q.v;
            if (q.w >= 0) path.replace(u, v, q.w, q.x);
            else if (q.w == -1) {
                values[u] = updates[v];
                if (depth[u] == 0) path.set(u, values[u]);
            } else if (!(depth[u] | depth[v])) out.push_back(path.query(u, v));
            else {
                int a = depth[u], b = depth[v];
                budget -= a+b;
                if (budget < 0) return false;
                S left = e(), right = e();
                while (a > b) { left = op(left, values[u]); u = parent[u]; --a; }
                while (b > a) { right = op(values[v], right); v = parent[v]; --b; }
                while (a && u != v) {
                    left = op(left, values[u]);
                    right = op(values[v], right);
                    u = parent[u];
                    v = parent[v];
                    --a;
                }
                S mid = u == v ? values[u] : path.query(u, v);
                out.push_back(op(op(left, mid), right));
            }
        }
        return true;
    }

    bool direct(std::vector<S>& values, std::vector<S>& out) const {
        int n = int(initial.size());
        std::vector<int> p(n, -1), next(n), deg(n), a, b;
        for (auto [x,y] : edges) {
            ++deg[x]; ++deg[y]; next[x] ^= y; next[y] ^= x;
        }
        for (int i = 0; i < n; ++i) if (deg[i] == 1) a.push_back(i);
        for (std::size_t i = 0; i < a.size(); ++i) {
            int x = a[i];
            if (!deg[x]) continue;
            int y = p[x] = next[x];
            next[y] ^= x;
            if (--deg[y] == 1) a.push_back(y);
        }
        // 直接たどる総量に上限を設け、深い木では LinkCutTree へ切り替える。
        std::int64_t budget = 40LL * (initial.size()+events.size());
        for (const auto& q : events) {
            int u = q.u, v = q.v;
            if (q.w >= 0) {
                int c = p[u] == v ? u : v;
                int w = q.w, x = q.x;
                if (w != c && x != c) {
                    int i = w, j = x;
                    while (i != c && j != c && i != -1 && j != -1) {
                        if (--budget < 0) return false;
                        i = p[i]; j = p[j];
                    }
                    if (j == c || i < 0) std::swap(w, x);
                } else if (x == c) std::swap(w, x);
                while (w != c) {
                    if (--budget < 0) return false;
                    int y = p[w];
                    p[w] = x;
                    x = w;
                    w = y;
                }
                p[c] = x;
            } else if (q.w == -1) values[u] = updates[v];
            else {
                a.clear();
                b.clear();
                for (; u != -1; u = p[u]) a.push_back(u);
                for (; v != -1; v = p[v]) b.push_back(v);
                budget -= a.size() + b.size();
                if (budget < 0) return false;
                int i = int(a.size())-1, j = int(b.size())-1;
                while (i && j && a[i-1] == b[j-1]) { --i; --j; }
                S ans = values[a[0]];
                for (int k = 1; k <= i; ++k) ans = op(ans, values[a[k]]);
                while (j) ans = op(ans, values[b[--j]]);
                out.push_back(ans);
            }
        }
        return true;
    }

public:
    OfflineDynamicTreePath(std::vector<S> values, std::vector<std::pair<int,int>> tree)
        : initial(std::move(values)), edges(std::move(tree)) {
        if (initial.size() > std::size_t(std::numeric_limits<int>::max()/4))
            throw std::length_error("OfflineDynamicTreePath size");
        assert(edges.size() + (initial.empty() ? 0 : 1) == initial.size());
        for (auto [u,v] : edges) { check(u); check(v); }
    }
    void reserve(int n) { events.reserve(n); }
    void relink(int u, int v, int w, int x) {
        check(u); check(v); check(w); check(x);
        events.push_back({u, v, w, x});
    }
    void set(int u, const S& value) {
        check(u);
        events.push_back({u, int(updates.size()), -1, 0});
        updates.push_back(value);
    }
    int query_prod(int u, int v) {
        check(u); check(v);
        events.push_back({u, v, -2, 0});
        return queries++;
    }
    std::vector<S> solve() const {
        std::vector<S> out;
        if (!queries) return out;
        out.reserve(queries);
        {
            Layout layout(*this);
            std::vector<S> a = initial;
            if (!layout.line.empty() ? chain(layout, a, out) : direct(a, out)) return out;
        }
        out.clear();
        LinkCutTree<S, op, e, void, nullptr, nullptr, nullptr, Commutative> t(initial, edges);
        for (const auto& q : events) {
            if (q.w >= 0) {
                t.cut(q.u, q.v);
                t.link_unchecked(q.w, q.x);
            } else if (q.w == -1) t.set(q.u, updates[q.v]);
            else out.push_back(t.path_prod(q.u, q.v));
        }
        return out;
    }
};

#endif // OfflineDynamicTreePath_HPP
