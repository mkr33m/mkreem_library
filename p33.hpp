#ifndef OfflineDynamicTreePath_HPP
#define OfflineDynamicTreePath_HPP

#include "LinkCutTree.hpp"
#include <algorithm>
#include <array>
#include <cassert>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

// 木の辺交換と頂点の一点代入、両端を含む経路積をまとめて処理する。
template<class S, auto op, auto e, bool Commutative = false>
class OfflineDynamicTreePath {
    // w >= 0 は辺交換、-1 は更新（v は更新値の添字）、-2 は問い合わせ。
    struct Event { int u, v, w, x; };
    std::vector<S> initial, updates;
    std::vector<std::pair<int, int>> edges;
    std::vector<Event> events;
    int queries = 0;

    // 変化する部分がパスなら、連続した頂点を葉に詰めた平衡木で管理する。
    // 子への参照は 2 * 節点番号 + 向き。反転は参照の最下位ビットを変えるだけ。
    class Path {
        static constexpr int width = Commutative ? 64 : 16;
        static constexpr int tolerance = 5;
        static auto unit() {
            if constexpr (Commutative) return std::array<S, 1>{e()};
            else return std::array<S, 2>{e(), e()};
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
        const std::vector<int>& order;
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
                int k = 0;
                for (; k + 1 < count; k += 2) {
                    if constexpr (Rev) s = op(s, op(prod(keep[k]), prod(keep[k+1])));
                    else s = op(op(prod(keep[k+1]), prod(keep[k])), s);
                }
                if (k < count) {
                    if constexpr (Rev) s = op(s, prod(keep[k]));
                    else s = op(prod(keep[k]), s);
                }
            }
            int tip = tree[p.leaf].c[dir ^ 1];
            if constexpr (Rev) return op(s, range(tip, p.index));
            else return op(range(p.index, tip), s);
        }
    public:
        Path(const std::vector<int>& seq, const std::vector<S>& values, int changes)
            : place(values.size()), order(seq) {
            int n = int(order.size());
            a.reserve(n);
            for (int v : order) a.push_back(values[v]);
            tree.reserve(2 * std::min<std::size_t>(n, 2 * order.size() / width + changes + 2) + 1);
            tree.emplace_back();
            int root = build(0, n);
            tree[root >> 1].parent = 0;
        }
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
            __builtin_prefetch(&a[x.index]);
#else
            (void)v;
#endif
        }
        void set(int v, const S& value) {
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
            return op(fold<false>(x, l), fold<true>(y, r));
        }
        void replace(int u, int v, int w, int x) {
            if ((w == u && x == v) || (w == v && x == u)) return;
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
            int root = concat(part[0] ^ (u != w && u != x), part[1] ^ (v == w || v == x), i);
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
            int l = -1, r = -1;
            for (int v = 0; v < int(t.size()); ++v) {
                if (t[v].degree > 2) return;
                if (t[v].degree == 1) { r = l; l = v; }
            }
            if (r < 0) return;
            // 両端から独立にたどり、次の頂点の読み出しを並行させる。
            line.resize(t.size() - queue.size());
            int i = 0, j = int(line.size()) - 1, pl = 0, pr = 0;
            while (i < j) {
                line[i++] = l;
                line[j--] = r;
                int nl = t[l].near ^ pl, nr = t[r].near ^ pr;
                pl = l; pr = r;
                l = nl; r = nr;
            }
            if (i == j) line[i] = l;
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

    bool chain(Layout& layout, std::vector<S>& out) const {
        Path path(layout.line, initial, layout.changes);
        // 固定の枝では枝刈り後の次数は 0。以降は直近の更新番号 + 1 を記録する。
        auto value = [&](int x) -> S {
            int k = layout.t[x].degree;
            return k ? updates[k-1] : initial[x];
        };
        const auto& parent = layout.par;
        const auto& depth = layout.depth;
        std::int64_t budget = 32LL * (initial.size()+events.size());
        for (std::size_t i = 0; i < events.size(); ++i) {
            const auto& q = events[i];
            if (i+10 < events.size()) {
                const auto& f = events[i+10];
                path.warm(f.u);
                if (f.w != -1) path.warm(f.v);
            }
            if (i+3 < events.size()) {
                const auto& f = events[i+3];
                path.touch(f.u);
                if (f.w != -1) path.touch(f.v);
            }
            int u = q.u, v = q.v;
            if (q.w >= 0) path.replace(u, v, q.w, q.x);
            else if (q.w == -1) {
                if (path.on_path(u)) path.set(u, updates[v]);
                else layout.t[u].degree = v + 1;
            } else if (path.on_path(u) && path.on_path(v)) out.push_back(path.query(u, v));
            else {
                int a = depth[u], b = depth[v];
                budget -= a+b;
                if (budget < 0) return false;
                S left = e(), right = e();
                while (a > b) { left = op(left, value(u)); u = parent[u]; --a; }
                while (b > a) { right = op(value(v), right); v = parent[v]; --b; }
                while (a && u != v) {
                    left = op(left, value(u));
                    right = op(value(v), right);
                    u = parent[u];
                    v = parent[v];
                    --a;
                }
                // 枝の中で合流した場合だけ value を参照する。核の値は path が持つ。
                S mid = a ? value(u) : path.query(u, v);
                out.push_back(op(op(left, mid), right));
            }
        }
        return true;
    }

    bool direct(std::vector<S>& values, std::vector<S>& out) const {
        int n = int(initial.size());
        std::vector<int> p(n, -1), next(n), deg(n), a, b;
        for (auto [x, y] : edges) {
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
                // 切られる辺の子を c とし、c 側の新しい端点を w にそろえる。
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
                // 1 回で非常に深い探索が発生した場合も、残りの予算を待たず切り替える。
                if (a.size() + b.size() > 4096) return false;
                budget -= std::int64_t(a.size() + b.size());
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
    OfflineDynamicTreePath(std::vector<S> values, std::vector<std::pair<int, int>> tree)
        : initial(std::move(values)), edges(std::move(tree)) {
        if (initial.size() > std::size_t(std::numeric_limits<int>::max()/4))
            throw std::length_error("OfflineDynamicTreePath size");
        assert(edges.size() + (initial.empty() ? 0 : 1) == initial.size());
        for (auto [u, v] : edges) { check(u); check(v); }
    }
    void reserve(int n) {
        assert(n >= 0);
        events.reserve(n);
    }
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
            if (!layout.line.empty()) {
                if (chain(layout, out)) return out;
            } else {
                std::vector<S> a = initial;
                if (direct(a, out)) return out;
            }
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
