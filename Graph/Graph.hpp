#ifndef Graph_template_HPP
#define Graph_template_HPP

#include <algorithm>
#include <array>
#include <cassert>
#include <cstdint>
#include <deque>
#include <functional>
#include <initializer_list>
#include <iostream>
#include <limits>
#include <optional>
#include <queue>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>
#include "../DataStructure/UnionFind.hpp"

template <typename T = int>
struct Graph {
    // 辺の構造体
    struct Edge {
        int from, to;
        T cost;
        int id;

        Edge() : from(-1), to(-1), cost(-1), id(-1) {}
        Edge(int from, int to, T cost = 1, int id = -1) : from(from), to(to), cost(cost), id(id) {}

        bool operator<(const Edge &rhs) const { return cost < rhs.cost; }
        friend std::ostream& operator<<(std::ostream& os, const Edge& e) {
            return os << "(" << e.from << " -> " << e.to << "  weight: " << e.cost << ", id: " << e.id << ")";
        }
    };

    Graph() = default;
    Graph(int N) : N(N), M(0), G(N) {}

private:
    int N = 0, M = 0;
    bool has_directed_ = false;
    std::vector<std::vector<Edge>> G;

public:
    bool is_weighted = false;
    void add_edge(const int& u, const int& v, T w = 1) {
        // 隣接リスト中の端点を渡された場合も再確保の前に読み取る。
        const int a = u, b = v;
        G[a].push_back({a, b, w, M});
        G[b].push_back({b, a, w, M++});
        if (w != 1) {
            is_weighted = true;
        }
    }
    void add_directed_edge(const int& u, const int& v, T w = 1) {
        has_directed_ = true;
        G[u].push_back({u, v, w, M++});
        if (w != 1) {
            is_weighted = true;
        }
    }
    void read(const int& M, bool weighted = false, bool directed = false, int padding = 1) {
        for (int i = 0; i < M; i++) {
            int u, v; std::cin >> u >> v;
            u -= padding;
            v -= padding;
            T w(1);
            if (weighted) {
                is_weighted = true;
                std::cin >> w;
            }
            if (directed) {
                add_directed_edge(u, v, w);
            } else {
                add_edge(u, v, w);
            }
        }
    }
    int size() const { return N; }
    const std::vector<Edge>& operator[](int v) const { return G[v]; }
    std::vector<Edge>& operator[](int v) { return G[v]; }
    int edge_count() const { return M; }
    std::vector<Edge> edges() const {
        std::vector<Edge> es(M);
        for (int v = 0; v < N; v++) {
            for (const auto& nv : G[v]) {
                es[nv.id] = nv;
            }
        }
        return es;
    }

    // 逆向きにしても辺 ID を保つ。無向辺は両方向とも残す。
    Graph reversed() const {
        Graph g(N);
        g.is_weighted = is_weighted;
        g.has_directed_ = has_directed_;
        g.M = M;
        std::vector<std::size_t> degree(N);
        for (const auto& adj : G)
            for (const auto& e : adj) ++degree[e.to];
        for (int v = 0; v < N; ++v) g[v].reserve(degree[v]);
        for (const auto& adj : G)
            for (const auto& e : adj) g[e.to].emplace_back(e.to, e.from, e.cost, e.id);
        return g;
    }

private:
    static constexpr T inf() { return std::numeric_limits<T>::max(); }

    template <class U>
    static void checked_add(U& a, const U& b) {
        if constexpr (std::numeric_limits<U>::is_integer && std::numeric_limits<U>::is_bounded) {
            if ((b > 0 && a > std::numeric_limits<U>::max() - b) ||
                (b < 0 && a < std::numeric_limits<U>::lowest() - b))
                throw std::overflow_error("Graph: sum overflow");
        }
        a += b;
    }

    // 経路を復元する探索と本数を数える更新でキューを共通化する。
    template <bool CountPaths, class Sources, class Data>
    std::pair<std::vector<T>, std::vector<Data>> bfs_impl(const Sources& sources) const {
        std::vector<T> dist(N, inf());
        std::vector<Data> data(N);
        std::vector<int> queue;
        queue.reserve(N);
        for (int s : sources) {
            assert(0 <= s && s < N);
            if (dist[s] != inf()) continue;
            dist[s] = T(0);
            queue.push_back(s);
            if constexpr (CountPaths) data[s] = Data(1);
        }
        for (std::size_t i = 0; i < queue.size(); ++i) {
            int v = queue[i];
            T nd = dist[v] + T(1);
            for (const auto& e : G[v]) {
                if (dist[e.to] == inf()) {
                    if constexpr (std::numeric_limits<T>::is_integer && sizeof(T) < sizeof(int))
                        if (nd == inf()) throw std::overflow_error("Graph: BFS distance overflow");
                    dist[e.to] = nd;
                    queue.push_back(e.to);
                    if constexpr (CountPaths) data[e.to] = data[v];
                    else data[e.to] = e;
                } else if constexpr (CountPaths) {
                    if (dist[e.to] == nd) checked_add(data[e.to], data[v]);
                }
            }
        }
        return {std::move(dist), std::move(data)};
    }

public:
    using Paths = std::pair<std::vector<T>, std::vector<Edge>>;

private:

    template <class Sources>
    Paths bfs01_impl(const Sources& sources) const {
        std::vector<T> dist(N, inf());
        std::vector<Edge> prev(N);
        std::vector<unsigned char> done(N);
        std::deque<int> q;
        for (int s : sources) {
            assert(0 <= s && s < N);
            if (dist[s] != inf()) continue;
            dist[s] = T(0);
            q.push_back(s);
        }
        while (!q.empty()) {
            int v = q.front();
            q.pop_front();
            if (done[v]) continue;
            done[v] = 1;
            for (const auto& e : G[v]) {
                assert(e.cost == 0 || e.cost == 1);
                T nd = dist[v] + e.cost;
                if (nd >= dist[e.to]) continue;
                dist[e.to] = nd;
                prev[e.to] = e;
                if (e.cost == 0) q.push_front(e.to);
                else q.push_back(e.to);
            }
        }
        return {std::move(dist), std::move(prev)};
    }

    // Dijkstra の先頭距離は単調非減少。整数キーなら radix heap で比較を減らす。
    class RadixHeap {
        using Entry = std::pair<T, int>;
        std::array<std::vector<Entry>, std::numeric_limits<T>::digits + 1> bins_;
        T last_ = 0;
        std::size_t size_ = 0;

        int index(T key) const {
            auto x = static_cast<unsigned long long>(key) ^ static_cast<unsigned long long>(last_);
            return x ? 64 - __builtin_clzll(x) : 0;
        }

    public:
        bool empty() const { return !size_; }

        void emplace(T key, int v) {
            bins_[index(key)].emplace_back(key, v);
            ++size_;
        }

        Entry top() {
            if (bins_[0].empty()) {
                int i = 1;
                while (bins_[i].empty()) ++i;
                auto& bucket = bins_[i];
                last_ = bucket.front().first;
                for (const auto& x : bucket) last_ = std::min(last_, x.first);
                // このバケットの全キーが、より下位のバケットへ移る。
                for (const auto& x : bucket) bins_[index(x.first)].push_back(x);
                bucket.clear();
            }
            return bins_[0].back();
        }

        void pop() {
            bins_[0].pop_back();
            --size_;
        }
    };

    template <class Sources>
    Paths dijkstra_impl(const Sources& sources) const {
        using Entry = std::pair<T, int>;
        std::vector<T> dist(N, inf());
        std::vector<Edge> prev(N);
        using Heap = std::priority_queue<Entry, std::vector<Entry>, std::greater<Entry>>;
        std::conditional_t<std::is_integral_v<T> && sizeof(T) <= 8, RadixHeap, Heap> q;
        for (int s : sources) {
            assert(0 <= s && s < N);
            if (dist[s] != inf()) continue;
            dist[s] = T(0);
            q.emplace(T(0), s);
        }
        while (!q.empty()) {
            auto [d, v] = q.top();
            q.pop();
            if (d > dist[v]) continue;
            for (const auto& e : G[v]) {
                if (e.cost < T(0)) throw std::invalid_argument("Graph: Dijkstra requires nonnegative weights");
                if constexpr (std::numeric_limits<T>::is_integer)
                    if (e.cost > inf() - d) continue;
                T nd = d + e.cost;
                if (nd >= dist[e.to]) continue;
                dist[e.to] = nd;
                prev[e.to] = e;
                q.emplace(nd, e.to);
            }
        }
        return {std::move(dist), std::move(prev)};
    }

public:
    Paths BFS(const int& start) const { return bfs_impl<false, int[1], Edge>({start}); }
    Paths BFS(const std::vector<int>& starts) const {
        return bfs_impl<false, std::vector<int>, Edge>(starts);
    }
    Paths BFS(std::initializer_list<int> starts) const {
        return bfs_impl<false, std::initializer_list<int>, Edge>(starts);
    }
    Paths BFS01(const int& start) const { return bfs01_impl<int[1]>({start}); }
    Paths BFS01(const std::vector<int>& starts) const { return bfs01_impl(starts); }
    Paths BFS01(std::initializer_list<int> starts) const { return bfs01_impl(starts); }
    Paths Dijkstra(int start) const { return dijkstra_impl<int[1]>({start}); }
    Paths Dijkstra(const std::vector<int>& starts) const { return dijkstra_impl(starts); }
    Paths Dijkstra(std::initializer_list<int> starts) const { return dijkstra_impl(starts); }

    // 辺の重みを無視し、平行辺を別々に数える。始点の重複は無視する。
    template <class Count = long long>
    std::pair<std::vector<T>, std::vector<Count>> count_shortest_paths(int start) const {
        return bfs_impl<true, int[1], Count>({start});
    }
    template <class Count = long long>
    std::pair<std::vector<T>, std::vector<Count>> count_shortest_paths(const std::vector<int>& starts) const {
        return bfs_impl<true, std::vector<int>, Count>(starts);
    }

    template <class Count = long long>
    std::pair<std::vector<T>, std::vector<Count>> count_shortest_paths(std::initializer_list<int> starts) const {
        return bfs_impl<true, std::initializer_list<int>, Count>(starts);
    }

    // 多始点のときは直前の辺がない頂点まで戻る。
    std::vector<Edge> path(int target, const std::vector<Edge>& prev) const {
        assert(0 <= target && target < N);
        std::vector<Edge> route;
        for (int v = target; prev[v].id != -1; v = prev[v].from) route.push_back(prev[v]);
        std::reverse(route.begin(), route.end());
        return route;
    }

    std::vector<Edge> path(const int& start, const int& target, const std::vector<Edge>& prev) const {
        std::vector<Edge> route;
        for (int v = target; v != start; v = prev[v].from) {
            if (prev[v].id == -1) return {};
            route.push_back(prev[v]);
        }
        std::reverse(route.begin(), route.end());
        return route;
    }

    // k 回目に更新された頂点だけから、次の周回で一斉に緩和する。
    // 64 bit までの整数では中間値 (たかだか N 辺の和) を広げて保持する。
    std::pair<std::vector<T>, std::vector<bool>> bellman_ford_with_negative_cycle(int start) const {
        assert(0 <= start && start < N);
        using Wide = std::conditional_t<std::numeric_limits<T>::is_integer && sizeof(T) <= 8,
                                        __int128_t, T>;
        constexpr Wide unreachable = std::numeric_limits<Wide>::max();
        std::vector<Wide> d(N, unreachable), previous;
        std::vector<int> current{start}, next, stamp(N, -1);
        d[start] = Wide(0);
        for (int round = 0; round < N && !current.empty(); ++round) {
            previous.clear();
            for (int v : current) previous.push_back(d[v]);
            next.clear();
            for (std::size_t i = 0; i < current.size(); ++i) {
                for (const auto& e : G[current[i]]) {
                    Wide nd = previous[i];
                    if constexpr (sizeof(T) > 8) checked_add(nd, static_cast<Wide>(e.cost));
                    else nd += static_cast<Wide>(e.cost);
                    if (nd >= d[e.to]) continue;
                    d[e.to] = nd;
                    if (stamp[e.to] != round) {
                        stamp[e.to] = round;
                        next.push_back(e.to);
                    }
                }
            }
            current.swap(next);
        }
        // N 回目に改善した頂点とその先だけが負閉路の影響を受ける。
        std::vector<bool> affected(N);
        for (int v : current) affected[v] = true;
        for (std::size_t i = 0; i < current.size(); ++i) {
            for (const auto& e : G[current[i]]) {
                if (affected[e.to]) continue;
                affected[e.to] = true;
                current.push_back(e.to);
            }
        }
        std::vector<T> dist(N, inf());
        for (int v = 0; v < N; ++v) {
            if (affected[v]) dist[v] = std::numeric_limits<T>::lowest();
            else if (d[v] != unreachable) {
                if (d[v] < std::numeric_limits<T>::lowest() || d[v] >= inf())
                    throw std::overflow_error("Graph: distance overflow");
                dist[v] = static_cast<T>(d[v]);
            }
        }
        return {std::move(dist), std::move(affected)};
    }

    std::pair<std::vector<T>, bool> bellman_ford(int start) const {
        auto [dist, affected] = bellman_ford_with_negative_cycle(start);
        bool negative = std::find(affected.begin(), affected.end(), true) != affected.end();
        return {std::move(dist), negative};
    }

private:
    // 非負で単純路の長さが上から抑えられる場合は、番兵同士も安全に加算できる。
    std::vector<std::vector<T>> bounded_warshall_floyd() const {
        const int n = N;
        const T sentinel = inf() / 2;
        std::vector<std::vector<T>> d(N, std::vector<T>(N, sentinel));
        for (int v = 0; v < N; ++v) {
            d[v][v] = T(0);
            for (const auto& e : G[v]) d[v][e.to] = std::min(d[v][e.to], e.cost);
        }
        for (int k = 0; k < N; ++k) {
            const auto& row = d[k];
            for (auto& dst : d) {
                T a = dst[k];
                if (a == sentinel) continue;
                for (int j = 0; j < n; ++j)
                    dst[j] = std::min(dst[j], T(a + row[j]));
            }
        }
        for (auto& row : d) std::replace(row.begin(), row.end(), sentinel, inf());
        return d;
    }

    // 負辺があれば、T を一時的に超えた経路も後から最短になる可能性がある。
    // 32 bit 以下は 64 bit、64 bit は 128 bit に広げる。単純路は必ず
    // (-sentinel, sentinel) に収まり、負閉路で際限なく下がるときだけ下限を設ける。
    std::vector<std::vector<T>> signed_warshall_floyd() const {
        using Wide = std::conditional_t<(sizeof(T) <= 4), long long, __int128_t>;
        constexpr Wide sentinel = std::numeric_limits<Wide>::max() / 2;
        const int n = N;
        std::vector<std::vector<Wide>> d(n, std::vector<Wide>(n, sentinel));
        for (int v = 0; v < n; ++v) {
            d[v][v] = 0;
            for (const auto& e : G[v]) d[v][e.to] = std::min<Wide>(d[v][e.to], e.cost);
        }
        for (int k = 0; k < n; ++k) {
            const auto& row = d[k];
            for (auto& dst : d) {
                Wide a = dst[k];
                if (a == sentinel) continue;
                for (int j = 0; j < n; ++j) {
                    Wide b = row[j];
                    if (b != sentinel) dst[j] = std::min(dst[j], std::max(-sentinel, a + b));
                }
            }
        }
        std::vector<std::vector<T>> result(n);
        for (int i = 0; i < n; ++i) {
            result[i].reserve(n);
            for (Wide x : d[i])
                result[i].push_back(T(std::clamp<Wide>(x, std::numeric_limits<T>::lowest(), inf())));
        }
        return result;
    }

public:
    // 未到達は inf()。負閉路があるかどうかは対角成分の負値で判定できる。
    std::vector<std::vector<T>> warshall_floyd() const {
        const int n = N;
        if constexpr (std::numeric_limits<T>::is_integer) {
            const T limit = (inf() / 2 - 1) / std::max(1, n - 1);
            bool bounded = true;
            for (const auto& adj : G) {
                for (const auto& e : adj) {
                    if constexpr (std::is_signed_v<T> && sizeof(T) <= 8)
                        if (e.cost < 0) return signed_warshall_floyd();
                    if (e.cost < 0 || e.cost > limit) bounded = false;
                }
            }
            if (bounded) return bounded_warshall_floyd();
        }
        std::vector<std::vector<T>> d(N, std::vector<T>(N, inf()));
        for (int v = 0; v < N; ++v) {
            d[v][v] = T(0);
            for (const auto& e : G[v]) d[v][e.to] = std::min(d[v][e.to], e.cost);
        }
        for (int k = 0; k < N; ++k) {
            const auto& row = d[k];
            for (auto& dst : d) {
                T a = dst[k];
                if (a == inf()) continue;
                for (int j = 0; j < n; ++j) {
                    T b = row[j];
                    if (b == inf()) continue;
                    if constexpr (std::numeric_limits<T>::is_integer) {
                        if (a > 0 && b > inf() - a) continue;
                        if (a < 0 && b < std::numeric_limits<T>::lowest() - a) {
                            dst[j] = std::numeric_limits<T>::lowest();
                            continue;
                        }
                    }
                    dst[j] = std::min(dst[j], T(a + b));
                }
            }
        }
        return d;
    }

    struct TopologicalOrder {
        std::vector<int> order;
        bool is_dag = true, unique = true;
    };

    // 入次数 0 の候補が常に 1 個なら一意。閉路がある場合は取り出せた部分だけ残す。
    TopologicalOrder topological_sort(bool lexicographical = false) const {
        std::vector<std::size_t> indegree(N);
        for (const auto& adj : G)
            for (const auto& e : adj) ++indegree[e.to];
        TopologicalOrder result;
        auto& order = result.order;
        order.reserve(N);
        for (int v = 0; v < N; ++v)
            if (!indegree[v]) order.push_back(v);
        if (lexicographical) {
            std::priority_queue<int, std::vector<int>, std::greater<int>> q(order.begin(), order.end());
            order.clear();
            while (!q.empty()) {
                if (q.size() > 1) result.unique = false;
                int v = q.top();
                q.pop();
                order.push_back(v);
                for (const auto& e : G[v])
                    if (--indegree[e.to] == 0) q.push(e.to);
            }
        } else {
            for (std::size_t i = 0; i < order.size(); ++i) {
                if (i + 1 < order.size()) result.unique = false;
                for (const auto& e : G[order[i]])
                    if (--indegree[e.to] == 0) order.push_back(e.to);
            }
        }
        if (static_cast<int>(order.size()) != N) result.is_dag = result.unique = false;
        return result;
    }

    // start = -1 は全頂点を始点候補とし、長さ 0 の経路を認める。
    Paths dag_longest_path(int start = -1) const {
        assert(-1 <= start && start < N);
        auto topo = topological_sort();
        if (!topo.is_dag) throw std::invalid_argument("Graph: expected a DAG");
        std::vector<T> dist(N, start == -1 ? T(0) : std::numeric_limits<T>::lowest());
        std::vector<Edge> prev(N);
        if (start >= 0) dist[start] = T(0);
        for (int v : topo.order) {
            if (start >= 0 && v != start && prev[v].id == -1) continue;
            for (const auto& e : G[v]) {
                T nd = dist[v];
                checked_add(nd, e.cost);
                bool first = start >= 0 && e.to != start && prev[e.to].id == -1;
                if (first || nd > dist[e.to]) {
                    dist[e.to] = nd;
                    prev[e.to] = e;
                }
            }
        }
        return {std::move(dist), std::move(prev)};
    }

    template <class Count = long long>
    std::vector<Count> dag_path_count(int start) const {
        assert(0 <= start && start < N);
        auto topo = topological_sort();
        if (!topo.is_dag) throw std::invalid_argument("Graph: expected a DAG");
        std::vector<Count> ways(N);
        ways[start] = Count(1);
        for (int v : topo.order)
            for (const auto& e : G[v]) checked_add(ways[e.to], ways[v]);
        return ways;
    }

    // 有向閉路は directed=true。無向グラフでは親への同一 ID の辺だけを除く。
    std::vector<Edge> find_cycle() const { return find_cycle(has_directed_); }
    std::vector<Edge> find_cycle(bool directed) const {
        std::vector<unsigned char> state(N);
        std::vector<Edge> prev(N);
        std::vector<std::pair<int, std::size_t>> stack;
        stack.reserve(N);
        for (int s = 0; s < N; ++s) {
            if (state[s]) continue;
            state[s] = 1;
            stack.emplace_back(s, 0);
            while (!stack.empty()) {
                int v = stack.back().first;
                auto& next = stack.back().second;
                if (next == G[v].size()) {
                    state[v] = 2;
                    stack.pop_back();
                    continue;
                }
                const auto& e = G[v][next++];
                if (!directed && e.id == prev[v].id) continue;
                if (state[e.to] == 1) {
                    std::vector<Edge> cycle{e};
                    for (int u = v; u != e.to; u = prev[u].from) cycle.push_back(prev[u]);
                    std::reverse(cycle.begin(), cycle.end());
                    return cycle;
                }
                if (state[e.to] == 0) {
                    prev[e.to] = e;
                    state[e.to] = 1;
                    stack.emplace_back(e.to, 0);
                }
            }
        }
        return {};
    }

    // 反復 Tarjan 法。確定した成分への辺は order=N として無視する。
    // 縮約辺やグループが不要なら、ここで止めて余分な割り当てを省ける。
    std::pair<int, std::vector<int>> scc_ids() const {
        struct Frame { int v; std::size_t next; };
        std::vector<Frame> dfs;
        std::vector<int> active, order(N, -1), low(N), id(N);
        dfs.reserve(N);
        active.reserve(N);
        int now = 0, count = 0;
        auto enter = [&](int v) {
            order[v] = low[v] = now++;
            active.push_back(v);
            dfs.push_back({v, 0});
        };
        for (int root = 0; root < N; ++root) {
            if (order[root] != -1) continue;
            enter(root);
            while (!dfs.empty()) {
                auto& frame = dfs.back();
                const int v = frame.v;
                if (frame.next < G[v].size()) {
                    int w = G[v][frame.next++].to;
                    if (order[w] == -1) enter(w);
                    else low[v] = std::min(low[v], order[w]);
                    continue;
                }
                dfs.pop_back();
                if (low[v] == order[v]) {
                    for (;;) {
                        int w = active.back();
                        active.pop_back();
                        id[w] = count;
                        order[w] = N;
                        if (w == v) break;
                    }
                    ++count;
                } else {
                    int parent = dfs.back().v;
                    low[parent] = std::min(low[parent], low[v]);
                }
            }
        }
        for (int& c : id) c = count - 1 - c;
        return {count, std::move(id)};
    }

    struct SCC {
        std::vector<int> id;
        std::vector<std::vector<int>> groups, dag;
        std::vector<bool> has_cycle;

        int size() const { return static_cast<int>(groups.size()); }
        bool same(int u, int v) const { return id[u] == id[v]; }

        // 各成分から有向閉路へ到達できるか（自身を含む）。
        std::vector<bool> can_reach_cycle() const {
            auto result = has_cycle;
            for (int i = size() - 1; i >= 0; --i) {
                if (result[i]) continue;
                for (int j : dag[i]) {
                    if (result[j]) {
                        result[i] = true;
                        break;
                    }
                }
            }
            return result;
        }
    };

    // 成分番号はトポロジカル順。元の辺の重みは使わず、無向辺は両方向の辺とみなす。
    SCC scc(bool deduplicate = true) const {
        auto [k, ids] = scc_ids();
        SCC result;
        result.id = std::move(ids);
        result.groups.resize(k);
        result.dag.resize(k);
        result.has_cycle.resize(k);
        std::vector<int> mark(k);
        for (int c : result.id) ++mark[c];
        for (int i = 0; i < k; ++i) {
            result.groups[i].reserve(mark[i]);
            result.has_cycle[i] = mark[i] > 1;
            mark[i] = -1;
        }
        for (int v = 0; v < N; ++v) result.groups[result.id[v]].push_back(v);
        for (int i = 0; i < k; ++i) {
            for (int v : result.groups[i]) {
                for (const auto& e : G[v]) {
                    int j = result.id[e.to];
                    if (j == i) {
                        if (e.to == v) result.has_cycle[i] = true;
                    } else if (!deduplicate || mark[j] != i) {
                        result.dag[i].push_back(j);
                        mark[j] = i;
                    }
                }
            }
        }
        return result;
    }

    // 有向辺は向きを無視し、弱連結成分を返す。
    std::vector<std::vector<int>> connected_components() const {
        UnionFind uf(N);
        for (const auto& adj : G)
            for (const auto& e : adj)
                if (has_directed_ || e.from < e.to) uf.unite(e.from, e.to);
        return uf.groups();
    }

    std::optional<std::vector<int>> bipartite_coloring() const {
        std::vector<int> color(N, -1), queue;
        queue.reserve(N);
        Graph incoming = has_directed_ ? reversed() : Graph();
        auto visit = [&](int v, const std::vector<Edge>& adj) {
            for (const auto& e : adj) {
                if (color[e.to] == color[v]) return false;
                if (color[e.to] == -1) {
                    color[e.to] = color[v] ^ 1;
                    queue.push_back(e.to);
                }
            }
            return true;
        };
        for (int s = 0; s < N; ++s) {
            if (color[s] != -1) continue;
            color[s] = 0;
            queue.clear();
            queue.push_back(s);
            for (std::size_t i = 0; i < queue.size(); ++i) {
                int v = queue[i];
                if (!visit(v, G[v]) || (has_directed_ && !visit(v, incoming[v]))) return std::nullopt;
            }
        }
        return color;
    }

    template <class Sum>
    struct SpanningForest {
        Sum cost;
        std::vector<int> edge_ids;
        int components;
    };

    // Kruskal 法。無向グラフを想定し、同じ重みの辺は ID 昇順に採用する。
    template <class Sum = std::conditional_t<std::numeric_limits<T>::is_integer && sizeof(T) < 8,
                                             long long, T>>
    SpanningForest<Sum> minimum_spanning_forest() const {
        auto es = edges();
        std::sort(es.begin(), es.end(), [](const Edge& a, const Edge& b) {
            if (a.cost != b.cost) return a.cost < b.cost;
            return a.id < b.id;
        });
        UnionFind uf(N);
        SpanningForest<Sum> result{Sum(0), {}, N};
        result.edge_ids.reserve(std::min(N, M));
        for (const auto& e : es) {
            if (!uf.unite(e.from, e.to)) continue;
            checked_add(result.cost, static_cast<Sum>(e.cost));
            result.edge_ids.push_back(e.id);
            if (--result.components == 1) break;
        }
        return result;
    }
};

#endif // Graph_template_HPP
