#ifndef MinCostBFlow_HPP
#define MinCostBFlow_HPP

#include <algorithm>
#include <cassert>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

// 上下限付き最小費用 b-flow。供給を正、需要を負とする。
template<class Cap = long long, class Cost = long long>
class MinCostBFlow {
    static_assert(std::is_integral_v<Cap> && std::is_signed_v<Cap> && sizeof(Cap) <= 8);
    static_assert(std::is_integral_v<Cost> && std::is_signed_v<Cost> && sizeof(Cost) <= 8);
    using Wide = __int128;

public:
    struct Edge {
        int from, to;
        Cap lower, upper, flow;
        Cost cost;
    };
    using edge = Edge;

    explicit MinCostBFlow(int n = 0) : balance_(n), potential_(n) {}

    int size() const { return int(balance_.size()); }
    int edge_count() const { return int(edges_.size()); }
    void reserve(int m) { edges_.reserve(m); }

    void add_supply(int v, Cap amount) {
        assert(0 <= v && v < size());
        balance_[v] += amount;
    }
    void add_demand(int v, Cap amount) {
        assert(0 <= v && v < size());
        balance_[v] -= amount;
    }
    int add_edge(int from, int to, Cap lower, Cap upper, Cost cost) {
        assert(0 <= from && from < size() && 0 <= to && to < size());
        assert(lower <= upper);
        edges_.push_back({from, to, lower, upper, lower, cost});
        return edge_count() - 1;
    }

    Edge get_edge(int i) const {
        assert(0 <= i && i < edge_count());
        return edges_[i];
    }
    std::vector<Edge> edges() const { return edges_; }
    Wide cost() const { return cost_; }
    Cost potential(int v) const {
        assert(0 <= v && v < size());
        return potential_[v];
    }

    // 設定済みの供給・需要と辺から毎回解き直す。解は成功時のみ有効。
    bool solve() {
        const int n = size();
        assert(Wide(n) + edges_.size() <= std::numeric_limits<int>::max() / 2);
        auto b = balance_;
        Wide max_cost = 0, max_range = 0;
        for (auto& e : edges_) {
            e.flow = e.cost < 0 ? e.upper : e.lower;
            if (e.from == e.to) continue;
            b[e.from] -= e.flow;
            b[e.to] += e.flow;
            if (e.lower == e.upper) continue;
            max_cost = std::max(max_cost, e.cost < 0 ? -Wide(e.cost) : Wide(e.cost));
            max_range = std::max(max_range, Wide(e.upper) - e.lower);
        }
        Wide supply = 0, demand = 0;
        for (Wide x : b) {
            if (x > 0) supply += x;
            else demand -= x;
        }
        if (supply != demand) return false;
        if (supply == 0) {
            std::fill(potential_.begin(), potential_.end(), 0);
        } else {
            // 人工辺の費用は実辺の単純路より大きくする。
            const Wide penalty = n * max_cost + 1;
            constexpr Wide limit = std::numeric_limits<long long>::max();
            if (4 * penalty <= limit && max_range <= limit && supply < limit) {
                if (!simplex<long long>(b, supply + 1, penalty)) return false;
            } else {
                if (!simplex<Wide>(b, supply + 1, penalty)) return false;
            }
        }
        cost_ = 0;
        for (const auto& e : edges_) {
            if (__builtin_add_overflow(cost_, Wide(e.flow) * e.cost, &cost_))
                throw std::overflow_error("MinCostBFlow: cost overflow");
        }
        return true;
    }

private:
    std::vector<Wide> balance_;
    std::vector<Cost> potential_;
    std::vector<Edge> edges_;
    Wide cost_ = 0;

    struct Node {
        int parent, up, depth = 0;
        int first = -1, prev = -1, next = -1;
    };

    // ネットワーク単体法。基底木の各辺で子から親への残余容量を正に保つ。
    template<class T>
    bool simplex(const std::vector<Wide>& b, T inf, T penalty) {
        struct Arc {
            int from, to;
            T cost;
        };
        const int n = size();
        std::vector<Arc> arcs;
        std::vector<T> cap;
        arcs.reserve(edge_count());
        cap.reserve(2 * (edge_count() + n));
        for (const auto& e : edges_) {
            if (e.from == e.to || e.lower == e.upper) continue;
            if (e.cost < 0) arcs.push_back({e.to, e.from, -T(e.cost)});
            else arcs.push_back({e.from, e.to, T(e.cost)});
            cap.push_back(T(e.upper) - e.lower);
            cap.push_back(0);
        }
        const int m = int(arcs.size());
        if (!m) return false;

        std::vector<T> p(n + 1);
        std::vector<Node> tree(n + 1);
        auto link = [&](int v, int parent, int up) {
            Node& t = tree[v];
            t.parent = parent;
            t.up = up;
            t.prev = -1;
            t.next = tree[parent].first;
            if (t.next != -1) tree[t.next].prev = v;
            tree[parent].first = v;
        };
        // 頂点 n を根とする星。人工辺の費用は根に入る向きが 0、出る向きが penalty。
        for (int v = 0; v < n; ++v) {
            link(v, n, 2 * (m + v));
            tree[v].depth = 1;
            const T f = T(b[v]);
            p[v] = f < 0 ? penalty : 0;
            cap.push_back(f < 0 ? -f : inf - f);
            cap.push_back(f < 0 ? inf + f : f);
        }

        // 非基底辺は残余容量のある向きに揃える。基底辺は被約費用が 0。
        // 疎なときは候補を広めに探し、基底木の更新回数を抑える。
        const int block = std::max(8, int((m <= 16LL * n ? 3 : 1) * std::sqrt(m)));
        int pos = 0;
        while (true) {
            T best = 0;
            int in = -1;
            for (int left = m; left > 0 && in == -1; ) {
                int count = std::min({left, block, m - pos});
                left -= count;
                const int end = pos + count;
                for (; pos < end; ++pos) {
                    const auto& e = arcs[pos];
                    T rc = e.cost + p[e.from] - p[e.to];
                    if (rc < best) best = rc, in = pos;
                }
                if (pos == m) pos = 0;
            }
            if (in == -1) break;
            const int a = arcs[in].from, z = arcs[in].to;
            int x = a, y = z, cut = -1;
            bool left_side = false;
            T delta = cap[2 * in];
            // 共通祖先→a→z→共通祖先の順で最後に飽和する辺を外す。
            while (x != y) {
                if (tree[x].depth >= tree[y].depth) {
                    T r = cap[tree[x].up ^ 1];
                    if (r < delta) delta = r, cut = x, left_side = true;
                    x = tree[x].parent;
                } else {
                    T r = cap[tree[y].up];
                    if (r <= delta) delta = r, cut = y, left_side = false;
                    y = tree[y].parent;
                }
            }
            if (delta != 0) {
                auto push = [&](int id) {
                    cap[id] -= delta;
                    cap[id ^ 1] += delta;
                };
                push(2 * in);
                for (int v = a; v != x; v = tree[v].parent) push(tree[v].up ^ 1);
                for (int v = z; v != x; v = tree[v].parent) push(tree[v].up);
            }
            int out = cut == -1 ? in : tree[cut].up / 2;
            if (out < m && cap[2 * out] == 0) {
                std::swap(cap[2 * out], cap[2 * out + 1]);
                std::swap(arcs[out].from, arcs[out].to);
                arcs[out].cost = -arcs[out].cost;
            }
            if (cut == -1) continue;

            // 切り離した部分木を新しい辺の端点で根付け直す。
            const int start = left_side ? a : z;
            int v = start, parent = left_side ? z : a, up = 2 * in + !left_side;
            while (true) {
                const Node& t = tree[v];
                int old = t.parent, rev = t.up ^ 1;
                if (t.prev == -1) tree[old].first = t.next;
                else tree[t.prev].next = t.next;
                if (t.next != -1) tree[t.next].prev = t.prev;
                link(v, parent, up);
                if (v == cut) break;
                parent = v;
                v = old;
                up = rev;
            }
            const T shift = left_side ? -best : best;
            v = start;
            while (true) {
                p[v] += shift;
                tree[v].depth = tree[tree[v].parent].depth + 1;
                if (tree[v].first != -1) {
                    v = tree[v].first;
                    continue;
                }
                while (v != start && tree[v].next == -1) v = tree[v].parent;
                if (v == start) break;
                v = tree[v].next;
            }
        }
        for (int v = 0; v < n; ++v) {
            if (cap[2 * (m + v) + (b[v] >= 0)] != 0) return false;
        }
        for (int v = 0; v < n; ++v) {
            if (p[v] < std::numeric_limits<Cost>::min() || p[v] > std::numeric_limits<Cost>::max())
                throw std::overflow_error("MinCostBFlow: potential overflow");
            potential_[v] = Cost(p[v]);
        }
        int i = 0;
        for (auto& e : edges_) {
            if (e.from == e.to || e.lower == e.upper) continue;
            e.flow = Cap(T(e.lower) + cap[2 * i + (arcs[i].from == e.from)]);
            ++i;
        }
        return true;
    }
};

#endif // MinCostBFlow_HPP
