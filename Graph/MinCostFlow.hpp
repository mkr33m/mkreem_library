#ifndef MinCostFlow_HPP
#define MinCostFlow_HPP

#include "Assignment.hpp"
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
    int edge_count() const { return int(edges_.size()) + (matrix_.empty() ? 0 : packed_); }
    void reserve(int m) { edges_.reserve(m); }

    [[gnu::always_inline]] int add_edge(int from, int to, Cap cap, Cost cost) {
        assert(0 <= from && from < n_ && 0 <= to && to < n_);
        assert(cap >= 0);
        if (matrix_.empty()) {
            edges_.emplace_back() = {from, to, cap, 0, cost};
            const int sz = int(edges_.size()), block = n_ - 2;
            if (sz == block || sz == 2LL * block) begin_pack(sz - block);
            return sz - 1;
        }
        if (from == next_u_ && to == next_v_ && cap == 1 && fits(cost)) {
            if (to == v0_) matrix_.emplace_back(width_);
            matrix_.back()[to - v0_] = int(cost);
            if (++next_v_ == v0_ + width_) {
                next_v_ = v0_;
                if (++next_u_ == u0_ + (n_ - 2 - width_)) next_u_ = -1;
            }
            return prefix_ + packed_++;
        }
        next_u_ = -1;
        edges_.emplace_back() = {from, to, cap, 0, cost};
        return int(edges_.size()) + packed_ - 1;
    }
    Edge get_edge(int i) const {
        assert(0 <= i && i < edge_count());
        if (!matrix_.empty() && i >= prefix_) {
            if (i < prefix_ + packed_) {
                int u = (i - prefix_) / width_, v = (i - prefix_) % width_;
                return {u0_ + u, v0_ + v, 1, Cap(!chosen_.empty() && chosen_[u] == v),
                        Cost(matrix_[u][v])};
            }
            i -= packed_;
        }
        return edges_[i];
    }
    std::vector<Edge> edges() const {
        if (matrix_.empty()) return edges_;
        std::vector<Edge> all;
        all.reserve(edge_count());
        for (int i = 0; i < edge_count(); ++i) all.push_back(get_edge(i));
        return all;
    }

    void reset() {
        chosen_.clear();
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

    // [prefix_, prefix_ + packed_) の単位容量辺だけを費用行列で保持する。
    // それ以外の辺は edges_ に順に並ぶ。chosen_ は割当後の各行の送流先。
    std::vector<std::vector<int>> matrix_;
    std::vector<int> chosen_;
    int prefix_ = 0, packed_ = 0, width_ = 0, u0_ = 0, v0_ = 0;
    int next_u_ = -1, next_v_ = -1;

    static bool fits(Cost c) {
        return std::numeric_limits<int>::min() <= c && c <= std::numeric_limits<int>::max();
    }

    // n 行 m 列で n <= m なら、始終点を除く頂点数 n + m 本で
    // 1 行目の幅と 2 行目の先頭 n 本が分かる。先頭と端点辺の直後の 2 箇所だけ試す。
    [[gnu::noinline]] void begin_pack(int first) {
        const int size = n_ - 2;
        if (size < 16) return;
        const int u = edges_[first].from, v = edges_[first].to;
        int m = 1;
        while (m < size && edges_[first + m].from == u) ++m;
        const int n = size - m;
        if (n < 4 || n > m || u > n_ - n || v > n_ - m || (u < v + m && v < u + n)) return;
        for (int k = 0; k < size; ++k) {
            const auto& e = edges_[first + k];
            if (e.from != u + (k >= m) || e.to != v + (k >= m ? k - m : k) ||
                e.cap != 1 || e.flow || !fits(e.cost)) return;
        }
        std::vector<std::vector<int>> a;
        a.reserve(n);
        a.emplace_back(m);
        a.emplace_back(m);
        for (int j = 0; j < m; ++j) a[0][j] = int(edges_[first + j].cost);
        for (int j = 0; j < n; ++j) a[1][j] = int(edges_[first + m + j].cost);
        matrix_ = std::move(a);
        prefix_ = first;
        u0_ = u;
        v0_ = v;
        width_ = m;
        packed_ = size;
        next_u_ = u + 1 + (n == m);
        next_v_ = v + (n == m ? 0 : n);
        edges_.resize(first);
    }

    // 追加送流・slope などでは元の辺番号と流量を復元し、通常の探索に戻す。
    void unpack() {
        const int m = int(edges_.size());
        edges_.resize(m + packed_);
        std::move_backward(edges_.begin() + prefix_, edges_.begin() + m, edges_.end());
        for (int i = 0; i < packed_; ++i)
            edges_[prefix_ + i] = get_edge(prefix_ + i);
        next_u_ = -1;
        packed_ = 0;
        std::vector<std::vector<int>>().swap(matrix_);
        std::vector<int>().swap(chosen_);
    }

    // 未送流の完全二部グラフで、小さい側をすべて割り当てる場合に限る。
    // 端点や挿入順は任意。多重辺は最安の 1 本だけで十分。
    bool assignment(int s, int t, Cap limit, Point& answer) {
        std::vector<int> side(n_), left, right;
        // 端点に接する辺が前後にまとまる場合、内部辺の検査と費用の転記を一度で済ませる。
        auto terminal = [&](int i) { return edges_[i].from == s || edges_[i].to == t; };
        const int stored = int(edges_.size());
        int first = 0, last = stored;
        while (first < last && terminal(first)) ++first;
        while (first < last && terminal(last - 1)) --last;
        // 端点辺で全頂点 (s, t を除く) が揃えば、[first, last) に別の端点辺は許されない。
        const bool grouped = stored - (last - first) == n_ - 2;
        auto collect = [&](int l, int r) {
            for (int i = l; i < r; ++i) {
                const auto& e = edges_[i];
                if (e.flow || e.to == s || e.from == t) return false;
                if (!terminal(i)) continue;
                if (e.cap != 1 || e.cost || (e.from == s && e.to == t)) return false;
                int v = e.from == s ? e.to : e.from;
                if (side[v]) return false;
                auto& ids = e.from == s ? left : right;
                ids.push_back(i);
                side[v] = e.from == s ? int(ids.size()) : -int(ids.size());
            }
            return true;
        };
        if (!collect(0, first) || (!grouped && !collect(first, last)) || !collect(last, stored))
            return false;
        const bool transpose = left.size() > right.size();
        if (transpose) left.swap(right);
        const int n = int(left.size()), m = int(right.size());
        if (n < 4 || n > limit || 1LL * n * m > edge_count() - n - m) return false;
        if (!matrix_.empty()) {
            if (first != stored || transpose || n != int(matrix_.size()) || m != width_ ||
                n * m != packed_ || !chosen_.empty()) return false;
            for (int i = 0; i < n; ++i) if (side[u0_ + i] <= 0) return false;
            for (int j = 0; j < m; ++j) if (side[v0_ + j] >= 0) return false;
            auto [total, p] = min_cost_assignment(matrix_);
            answer = {Cap(n), narrow(total)};
            chosen_ = std::move(p);
            for (int i = 0; i < n; ++i) {
                edges_[left[side[u0_ + i] - 1]].flow = 1;
                edges_[right[-side[v0_ + chosen_[i]] - 1]].flow = 1;
            }
            return true;
        }
        auto apply = [&](const auto& cost, const auto& index) {
            auto [total, p] = min_cost_assignment(cost);
            answer = {Cap(n), narrow(total)};
            for (int i = 0; i < n; ++i) {
                edges_[left[i]].flow = edges_[right[p[i]]].flow = 1;
                edges_[index(i * m + p[i])].flow = 1;
            }
        };
        // 行優先かつ各費用が int に収まる場合は、小さい行列を使い辺番号を計算で復元する。
        if (grouped && !transpose && last - first == n * m) {
            std::vector<std::vector<int>> cost(n, std::vector<int>(m));
            bool ordered = true;
            for (int i = 0; ordered && i < n; ++i) {
                const auto* row = edges_.data() + first + i * m;
                const int from = edges_[left[i]].to;
                for (int j = 0; j < m; ++j) {
                    const auto& e = row[j];
                    if (e.from != from || side[e.to] != -j - 1 || e.flow || !e.cap ||
                        e.cost < std::numeric_limits<int>::min() ||
                        e.cost > std::numeric_limits<int>::max()) {
                        ordered = false;
                        break;
                    }
                    cost[i][j] = int(e.cost);
                }
            }
            if (ordered) {
                apply(cost, [&](int k) { return first + k; });
                return true;
            }
        }
        // 一般の挿入順では、各組に対する最安の辺番号を記録する。
        std::vector<int> id(n * m, -1);
        int missing = n * m;
        for (int i = first; i < last; ++i) {
            const auto& e = edges_[i];
            if (grouped) {
                if (e.flow || e.to == s || e.from == t || terminal(i)) return false;
            } else if (terminal(i)) {
                continue;
            }
            if (!e.cap) continue;
            int a = side[e.from], b = side[e.to];
            if (a <= 0 || b >= 0) return false;
            int u = a - 1, v = -b - 1;
            if (transpose) std::swap(u, v);
            int& k = id[u * m + v];
            if (k == -1) --missing;
            if (k == -1 || e.cost < edges_[k].cost) k = i;
        }
        if (missing) return false;
        std::vector<std::vector<Cost>> cost(n, std::vector<Cost>(m));
        for (int i = 0; i < n; ++i)
            for (int j = 0; j < m; ++j) cost[i][j] = edges_[id[i * m + j]].cost;
        apply(cost, [&](int k) { return id[k]; });
        return true;
    }

    Point solve(int s, int t, Cap limit, std::vector<Point>* curve) {
        assert(0 <= s && s < n_ && 0 <= t && t < n_ && s != t && limit >= 0);
        if (!limit || !edge_count()) return {0, 0};
        assert(edge_count() <= std::numeric_limits<int>::max() / 2);
        if (!matrix_.empty()) {
            Point answer;
            if (!curve && assignment(s, t, limit, answer)) return answer;
            unpack();
        }
        if (!curve && limit >= 4 && edge_count() >= 2LL * n_) {
            Point answer;
            if (assignment(s, t, limit, answer)) return answer;
        }
        std::vector<int> start(n_ + 1);
        bool negative = false;
        const long long bound = std::numeric_limits<long long>::max() / (8LL * n_);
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
        std::vector<D> h(n_);
        if (negative) initialize(start, g, h);

        struct Item {
            D key;
            int v;
            bool operator<(const Item& other) const { return key > other.key; }
        };
        struct Search {
            std::vector<int> prev, stack, done, pending;
            std::vector<Item> heap;
            std::vector<D> dist;
            D low;

            explicit Search(int n) : prev(n), dist(n) {}
            void init(int s) {
                stack.clear();
                done.clear();
                heap.clear();
                pending.clear();
                std::fill(dist.begin(), dist.end(), std::numeric_limits<D>::max());
                dist[s] = low = 0;
                stack.push_back(s);
            }
            void push(int w, D nd, int e, bool defer) {
                const D old = dist[w];
                prev[w] = e;
                dist[w] = nd;
                if (nd == low) stack.push_back(w);
                else if (defer) {
                    // 費用 0 の領域を走査する間の多重更新をまとめる。
                    if (old == std::numeric_limits<D>::max()) pending.push_back(w);
                } else {
                    heap.push_back({nd, w});
                    std::push_heap(heap.begin(), heap.end());
                }
            }
            bool ready(D best) {
                if (!stack.empty()) return true;
                if (!pending.empty()) {
                    for (int v : pending) {
                        if (dist[v] && dist[v] < best) heap.push_back({dist[v], v});
                    }
                    pending.clear();
                    std::make_heap(heap.begin(), heap.end());
                }
                while (!heap.empty()) {
                    auto item = heap.front();
                    if (item.key >= best) return false;
                    std::pop_heap(heap.begin(), heap.end());
                    heap.pop_back();
                    if (dist[item.v] != item.key) continue;
                    low = item.key;
                    stack.push_back(item.v);
                    return true;
                }
                return false;
            }
        };
        // 疎グラフでは両端から探索し、候補の少ない側を伸ばす。
        const bool both = n_ >= 512 && limit > 1 &&
                          2LL * n_ < edge_count() && edge_count() <= 24LL * n_;
        Search front(n_), back(both ? n_ : 0);
        auto& prev = front.prev;
        const D inf = std::numeric_limits<D>::max();
        D best;
        auto shortest = [&]() {
            front.init(s);
            best = inf;
            int meet = -1;
            auto expand = [&](auto bidirectional, auto rev, Search& x, const Search& y) {
                int v = x.stack.back();
                x.stack.pop_back();
                x.done.push_back(v);
                const D base = x.low + (rev ? -h[v] : h[v]);
                for (int i = start[v]; i < start[v + 1]; ++i) {
                    const auto& e = g[i];
                    if (!(rev ? g[e.rev].cap : e.cap)) continue;
                    int w = e.to;
                    D nd = base + (rev ? h[w] - e.cost : e.cost - h[w]);
                    if (nd >= x.dist[w] || nd >= best) continue;
                    x.push(w, nd, e.rev, !bidirectional && x.low == 0);
                    if constexpr (bidirectional) {
                        if (y.dist[w] < best - nd) {
                            best = y.dist[w] + nd;
                            meet = w;
                            if (best - x.low == y.low) break;
                        }
                    } else if (w == t) {
                        best = nd;
                        if (best == x.low) break;
                    }
                }
            };
            if (!both) {
                while (front.ready(best) && front.low < best)
                    expand(std::false_type{}, std::false_type{}, front, back);
                if (best == inf) return false;
                if (best) for (int v : front.done) h[v] -= best - front.dist[v];
                return true;
            }

            back.init(t);
            while (front.ready(best) && back.ready(best) && front.low < best - back.low) {
                if (front.heap.size() + front.stack.size() <= back.heap.size() + back.stack.size())
                    expand(std::true_type{}, std::false_type{}, front, back);
                else
                    expand(std::true_type{}, std::true_type{}, back, front);
            }
            if (meet == -1) return false;
            // 左右の確定済み距離と未確定距離の間で最短距離を分割する。
            // 両方の確定集合をまたぐ辺も最短路の長さ以上なので被約費用は非負。
            D last = back.done.empty() ? 0 : back.dist[back.done.back()];
            D left = std::min(best - last, front.stack.empty() ? inf : front.low);
            D right = best - left;
            for (int v : front.done) h[v] -= left - front.dist[v];
            for (int v : back.done) h[v] += right - back.dist[v];
            for (int v = meet; v != t; ) {
                const auto& e = g[back.prev[v]];
                v = e.to;
                prev[v] = e.rev;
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
                auto& reverse = g[prev[v]];
                reverse.cap += f;
                g[reverse.rev].cap -= f;
            }
            const bool same = sent && best == 0;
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
