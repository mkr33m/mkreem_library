#ifndef MinCostFlow_HPP
#define MinCostFlow_HPP

#include <algorithm>
#include <cassert>
#include <limits>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

// 最小費用流。負辺も可。残余グラフに負閉路がある場合は MinCostBFlow を使う。
template<class Cap = long long, class Cost = long long>
class MinCostFlow {
    static_assert(std::is_integral_v<Cap> && std::is_signed_v<Cap> && sizeof(Cap) <= 8);
    static_assert(std::is_integral_v<Cost> && std::is_signed_v<Cost> && sizeof(Cost) <= 8);
    using Point = std::pair<Cap, Cost>;
    using Wide = __int128;

public:
    struct Edge {
        int from, to;
        Cap cap, flow;
        Cost cost;
    };
    using edge = Edge;

    MinCostFlow() = default;
    explicit MinCostFlow(int n) : n_(n) { assert(n >= 0); }

    int size() const { return n_; }
    int edge_count() const { return int(edges_.size()); }
    void reserve(int m) { edges_.reserve(m); }

    int add_edge(int from, int to, Cap cap, Cost cost) {
        assert(0 <= from && from < n_ && 0 <= to && to < n_);
        assert(cap >= 0);
        edges_.push_back({from, to, cap, 0, cost});
        return edge_count() - 1;
    }
    Edge get_edge(int i) const {
        assert(0 <= i && i < edge_count());
        return edges_[i];
    }
    std::vector<Edge> edges() const { return edges_; }

    void reset() {
        for (auto& e : edges_) e.flow = 0;
    }

    // 既に流した分を保ち、今回の流量と費用の増分を返す。
    Point flow(int s, int t) { return flow(s, t, std::numeric_limits<Cap>::max()); }
    Point flow(int s, int t, Cap limit) { return solve(s, t, limit, nullptr); }

    std::vector<Point> slope(int s, int t) { return slope(s, t, std::numeric_limits<Cap>::max()); }
    std::vector<Point> slope(int s, int t, Cap limit) {
        std::vector<Point> result{{0, 0}};
        solve(s, t, limit, &result);
        return result;
    }

private:
    int n_ = 0;
    std::vector<Edge> edges_;

    Point solve(int s, int t, Cap limit, std::vector<Point>* curve) {
        assert(0 <= s && s < n_ && 0 <= t && t < n_ && s != t && limit >= 0);
        if (!limit || edges_.empty()) return {0, 0};
        assert(edges_.size() <= std::numeric_limits<int>::max() / 2);
        std::vector<int> start(n_ + 1);
        bool negative = false;
        const long long bound = std::numeric_limits<long long>::max() / (4LL * n_);
        bool wide = false;
        for (const auto& e : edges_) {
            ++start[e.from];
            ++start[e.to];
            negative |= (e.cost < 0 && e.flow < e.cap) || (e.cost > 0 && e.flow > 0);
            wide |= (e.cost > bound || e.cost < -bound);
        }
        for (int v = 1; v <= n_; ++v) start[v] += start[v - 1];
        if (wide) return run<Wide>(s, t, limit, curve, start, negative);
        return run<long long>(s, t, limit, curve, start, negative);
    }

    template<class D>
    struct Arc {
        int to, rev;
        Cap cap;
        D cost;
    };

    // 仮想始点から全頂点に費用 0 の辺を張った Bellman-Ford。
    template<class D>
    void initialize(const std::vector<int>& start, const std::vector<Arc<D>>& g,
                    std::vector<D>& h) const {
        // DAG 部分を先に取り除く。頂点番号が逆順の長い負辺列にも線形時間。
        std::vector<int> queue(n_), depth(n_);
        for (const auto& e : g) if (e.cap) ++depth[e.to];
        int tail = 0;
        for (int v = 0; v < n_; ++v) if (!depth[v]) queue[tail++] = v;
        for (int k = 0; k < tail; ++k) {
            int v = queue[k];
            for (int i = start[v]; i < start[v + 1]; ++i) {
                const auto& e = g[i];
                if (!e.cap) continue;
                h[e.to] = std::min(h[e.to], h[v] + e.cost);
                if (!--depth[e.to]) queue[tail++] = e.to;
            }
        }
        if (tail == n_) return;
        std::vector<char> queued(n_);
        tail = 0;
        for (int v = 0; v < n_; ++v) if (depth[v]) {
            depth[v] = 0;
            queue[tail++] = v;
            queued[v] = true;
        }
        int head = 0, count = tail;
        if (tail == n_) tail = 0;
        while (count) {
            int v = queue[head];
            if (++head == n_) head = 0;
            --count;
            queued[v] = false;
            for (int i = start[v]; i < start[v + 1]; ++i) {
                const auto& e = g[i];
                if (!e.cap || h[e.to] <= h[v] + e.cost) continue;
                h[e.to] = h[v] + e.cost;
                if ((depth[e.to] = depth[v] + 1) >= n_)
                    throw std::invalid_argument("MinCostFlow: negative cycle");
                if (!queued[e.to]) {
                    queued[e.to] = true;
                    queue[tail] = e.to;
                    if (++tail == n_) tail = 0;
                    ++count;
                }
            }
        }
    }

    // 単価の等しい増加路が続いたら、被約費用 0 の辺だけでまとめて流す。
    // 頂点の再訪を避けた非再帰 DFS。取り残した経路は次の最短路探索で拾う。
    template<class D>
    Cap batch(int s, int t, Cap limit, const std::vector<int>& start,
              std::vector<Arc<D>>& g, const std::vector<D>& h) const {
        std::vector<int> cur = start, path{s};
        std::vector<char> active(n_);
        active[s] = true;
        Cap sent = 0;
        while (!path.empty()) {
            int v = path.back();
            int& i = cur[v];
            while (i < start[v + 1]) {
                const auto& e = g[i];
                if (e.cap && !active[e.to] && h[v] + e.cost == h[e.to]) break;
                ++i;
            }
            if (i == start[v + 1]) {
                path.pop_back();
                active[v] = false;
                if (!path.empty()) ++cur[path.back()];
            } else if (g[i].to != t) {
                path.push_back(g[i].to);
                active[g[i].to] = true;
            } else {
                Cap f = limit - sent;
                for (int u : path) f = std::min(f, g[cur[u]].cap);
                for (int u : path) {
                    auto& e = g[cur[u]];
                    e.cap -= f;
                    g[e.rev].cap += f;
                    active[u] = false;
                }
                sent += f;
                if (sent == limit) break;
                path.resize(1);
                active[s] = true;
            }
        }
        return sent;
    }

    template<class D>
    Point run(int s, int t, Cap limit, std::vector<Point>* curve,
              std::vector<int>& start, bool negative) {
        // 各頂点の末尾から詰め、start をそのまま先頭位置にする。
        std::vector<Arc<D>> g(2 * edges_.size());
        std::vector<int> pos(edge_count());
        for (int i = edge_count(); i-- > 0; ) {
            const auto& e = edges_[i];
            int a = --start[e.from], b = --start[e.to];
            g[a] = {e.to, b, Cap(e.cap - e.flow), D(e.cost)};
            g[b] = {e.from, a, e.flow, -D(e.cost)};
            pos[i] = a;
        }
        std::vector<D> h(n_), dist(n_);
        if (negative) initialize(start, g, h);

        struct Item {
            D key;
            int v;
            bool operator<(const Item& other) const { return key > other.key; }
        };
        std::vector<int> prev(n_), stack, done, pending;
        std::vector<Item> heap;
        const D inf = std::numeric_limits<D>::max();

        auto shortest = [&]() {
            std::fill(dist.begin(), dist.end(), inf);
            stack.clear();
            done.clear();
            pending.clear();
            heap.clear();
            dist[s] = 0;
            stack.push_back(s);
            D d = 0;
            bool built = false;
            while (true) {
                if (stack.empty()) {
                    if (!built) {
                        // 最初の距離層では同じ頂点への更新が多いので、最後に一度だけ積む。
                        for (int v : pending) {
                            if (dist[v] && dist[v] < dist[t]) heap.push_back({dist[v], v});
                        }
                        std::make_heap(heap.begin(), heap.end());
                        built = true;
                    }
                    if (heap.empty() || heap.front().key >= dist[t]) break;
                    auto item = heap.front();
                    std::pop_heap(heap.begin(), heap.end());
                    heap.pop_back();
                    if (dist[item.v] != item.key) continue;
                    d = item.key;
                    stack.push_back(item.v);
                }
                int v = stack.back();
                stack.pop_back();
                done.push_back(v);
                const D base = d + h[v];
                for (int i = start[v]; i < start[v + 1]; ++i) {
                    const auto& e = g[i];
                    if (!e.cap) continue;
                    int w = e.to;
                    D nd = base + e.cost - h[w];
                    if (nd >= dist[w] || nd >= dist[t]) continue;
                    prev[w] = e.rev;
                    if (nd == d) {
                        if (w == t) {
                            dist[t] = d;
                            break;
                        }
                        stack.push_back(w);
                    } else if (!built) {
                        if (dist[w] == inf) pending.push_back(w);
                    } else {
                        heap.push_back({nd, w});
                        std::push_heap(heap.begin(), heap.end());
                    }
                    dist[w] = nd;
                }
                if (dist[t] == d) break;
            }
            if (dist[t] == inf) return false;
            if (dist[t]) {
                for (int v : done) h[v] -= dist[t] - dist[v];
            }
            return true;
        };

        Cap sent = 0;
        Wide total = 0;
        while (sent < limit && shortest()) {
            Cap f = limit - sent;
            for (int v = t; v != s; v = g[prev[v]].to)
                f = std::min(f, g[g[prev[v]].rev].cap);
            for (int v = t; v != s; v = g[prev[v]].to) {
                auto& back = g[prev[v]];
                back.cap += f;
                g[back.rev].cap -= f;
            }
            const bool same = sent && dist[t] == 0;
            if (same && f < limit - sent)
                f += batch(s, t, Cap(limit - sent - f), start, g, h);
            sent += f;
            Wide delta;
            if (__builtin_mul_overflow(Wide(f), Wide(h[t] - h[s]), &delta) ||
                __builtin_add_overflow(total, delta, &total))
                throw std::overflow_error("MinCostFlow: cost overflow");
            if (curve) {
                if (same) curve->pop_back();
                curve->emplace_back(sent, narrow(total));
            }
        }
        Point result{sent, narrow(total)};
        for (int i = 0; i < edge_count(); ++i)
            edges_[i].flow = edges_[i].cap - g[pos[i]].cap;
        return result;
    }

    static Cost narrow(Wide x) {
        if (x < std::numeric_limits<Cost>::min() || x > std::numeric_limits<Cost>::max())
            throw std::overflow_error("MinCostFlow: cost overflow");
        return Cost(x);
    }
};

#endif // MinCostFlow_HPP
