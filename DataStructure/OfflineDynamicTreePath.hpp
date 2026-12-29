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

    using Path = link_cut_tree_detail::Path<S, op, e, Commutative>;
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
        Path path(std::move(layout.line), initial, layout.changes);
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
