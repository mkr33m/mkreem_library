#ifndef MaxFlow_HPP
#define MaxFlow_HPP

#include <algorithm>
#include <cassert>
#include <limits>
#include <utility>
#include <vector>

// 双方向 BFS と非再帰のブロッキングフローによる Dinic 法。
template<class Cap = long long>
class MaxFlow {
public:
    struct edge {
        int from, to;
        Cap cap, flow;
    };

private:
    struct Arc {
        int to;
        unsigned rev;
        Cap cap;
    };
    std::vector<unsigned> start_, pos_;
    std::vector<Arc> arcs_;
    std::vector<edge> pending_;

    std::vector<unsigned> pending_degrees() const {
        std::vector<unsigned> count(start_.size());
        for (const auto& e : pending_) {
            ++count[e.from];
            ++count[e.to];
        }
        return count;
    }

    // 既存の流量と辺番号を保ったまま、残余グラフを CSR にまとめる。
    void build(std::vector<unsigned> end) {
        int m = edge_count();
        unsigned added = 0;
        for (int v = 0; v < size(); ++v) {
            added += end[v];
            end[v] = start_[v + 1] + added;
        }
        end.back() = 2u * m;
        std::vector<Arc> next(2u * m);
        pos_.reserve(m);
        auto insert = [&](const edge& e) {
            unsigned i = --end[e.from];
            unsigned j = --end[e.to];
            next[i] = {e.to, j, Cap(e.cap - e.flow)};
            next[j] = {e.from, i, e.flow};
            return i;
        };
        for (int i = 0; i < int(pos_.size()); ++i) pos_[i] = insert(get_edge(i));
        for (const auto& e : pending_) pos_.push_back(insert(e));
        std::vector<edge>().swap(pending_);
        start_.swap(end);
        arcs_.swap(next);
    }

    // ひとつのキューを両端から使う。始点側は +1 から増加、終点側は -1 から減少。
    struct Frontier {
        int first, last, depth;
    };

    template<int step>
    bool expand(Frontier& f, int* q, int* level) const {
        int stop = f.last;
        for (; f.first != stop; f.first += step) {
            int v = q[f.first];
            for (unsigned i = start_[v]; i < start_[v + 1]; ++i) {
                const Arc& e = arcs_[i];
                if (step == 1 && !e.cap) continue;
                int d = level[e.to];
                if (step == 1 ? d > 0 : d < 0) continue;
                if (step == -1 && !arcs_[e.rev].cap) continue;
                if (d) return true;
                level[e.to] = f.depth + step;
                q[f.last] = e.to;
                f.last += step;
            }
        }
        f.depth += step;
        return false;
    }

    // 長さ 3 の経路群では、端の単位容量を「頂点ごとに相手は一つ」で表せる。
    // 中間の正容量の辺だけを、逆辺番号や容量を持たない隣接リストにする。
    struct Matching {
        int n;
        std::vector<int> degree, adj, mate;
        std::vector<signed char> side;
        std::vector<unsigned> off;

        explicit Matching(int size)
            : n(size), degree(n), mate(n, -1), side(n), off(std::size_t(n) + 1) {}

        void init() {
            unsigned m = 0;
            for (int u = 0; u < n; ++u) off[u] = m += degree[u];
            off[n] = m;
            adj.resize(m);
        }

        void add(int u, int v) {
            adj[--off[u]] = v;
            adj[--off[v]] = u;
        }

        // まず残り次数 1 の頂点を優先し、続いて貪欲に組を作る。
        template<class Amount>
        bool solve(Amount limit, Amount& sent, int dir) {
            std::vector<int> leaf;
            leaf.reserve(n);
            for (int u = 0; u < n; ++u) if (degree[u] == 1) leaf.push_back(u);
            while (!leaf.empty() && sent < limit) {
                int u = leaf.back();
                leaf.pop_back();
                if (mate[u] >= 0) continue;
                for (unsigned i = off[u]; i < off[u + 1]; ++i) {
                    int v = adj[i];
                    if (mate[v] >= 0) continue;
                    mate[u] = v;
                    mate[v] = u;
                    ++sent;
                    for (unsigned j = off[v]; j < off[v + 1]; ++j) {
                        int w = adj[j];
                        if (--degree[w] == 1) leaf.push_back(w);
                    }
                    break;
                }
            }
            for (int u = 0; u < n && sent < limit; ++u) {
                if (side[u] == dir || mate[u] >= 0) continue;
                for (unsigned i = off[u]; i < off[u + 1]; ++i) {
                    int v = adj[i];
                    if (mate[v] >= 0) continue;
                    mate[u] = v;
                    mate[v] = u;
                    ++sent;
                    break;
                }
            }
            if (sent == limit) return true;

            // 空いている頂点から交互路の距離を計算し、反対側の空きは FIFO で割り当て直す。
            auto& q = leaf;
            auto& dist = degree;
            q.clear();
            std::vector<int> work;
            work.reserve(n);
            for (int u = 0; u < n; ++u) {
                if (mate[u] >= 0 || off[u] == off[u + 1]) continue;
                if (side[u] == dir) q.push_back(u);
                else work.push_back(u);
            }
            if (work.empty() || q.empty()) return true;
            int roots = int(q.size());
            q.resize(n);
            // 1 回の取り出しで追加は高々 1 個なので、初期長のリングで足りる。
            const int capacity = int(work.size());
            int read = 0, write = 0, waiting = capacity;
            for (int round = 0; round < 16; ++round) {
                std::fill(dist.begin(), dist.end(), n);
                int sz = 0;
                for (int i = 0; i < roots; ++i) {
                    int u = q[i];
                    if (mate[u] < 0) {
                        dist[u] = 0;
                        q[sz++] = u;
                    }
                }
                roots = sz;
                int free_count = roots;

                bool path = false;
                for (int p = 0; p < sz; ++p) {
                    int u = q[p], d = dist[u] + 1;
                    for (unsigned i = off[u]; i < off[u + 1]; ++i) {
                        int z = mate[adj[i]];
                        if (z < 0) {
                            path = true;
                            // 根が 1 つなら距離を 1 ずつ下げて復元し、この側を飽和できる。
                            if (roots == 1) {
                                int v = adj[i];
                                while (true) {
                                    mate[v] = u;
                                    std::swap(mate[u], v);
                                    if (v < 0) break;
                                    unsigned k = off[v];
                                    while (dist[adj[k]] != dist[u] - 1) ++k;
                                    u = adj[k];
                                }
                                ++sent;
                                return true;
                            }
                            continue;
                        }
                        int old = dist[z];
                        // q に入るのは片側だけ。反対側も非空なので末尾に 1 枠ある。
                        q[sz] = z;
                        sz += old == n;
                        dist[z] = std::min(old, d);
                    }
                }
                if (!path) return true;
                // 増加路が残るまま打ち切るときは、元の網の Dinic に引き継ぐ。
                if (!waiting) return false;
                // 初回は多めに割り当て、以後は距離をこまめに更新する。
                long long budget = static_cast<long long>(adj.size()) * (round == 0 ? 5 : 3) / 16;
                while (budget > 0 && waiting) {
                    int v = work[read++];
                    if (read == capacity) read = 0;
                    --waiting;
                    unsigned lo = off[v], hi = off[v + 1];
                    int best = n, next = n, u = -1;
                    // 最初の 3 候補の最小値と次点をまとめて求める。
                    if (hi - lo >= 3) {
                        int a = adj[lo], b = adj[lo + 1], c = adj[lo + 2];
                        int x = dist[a], y = dist[b], z = dist[c];
                        int low = std::min(x, y);
                        int high = std::max(x, y);
                        u = z < low ? c : (x <= y ? a : b);
                        next = std::min(high, std::max(low, z));
                        best = std::min(low, z);
                        lo += 3;
                    }
                    for (unsigned i = lo; i < hi; ++i) {
                        int w = adj[i], d = dist[w];
                        next = std::min(next, std::max(best, d));
                        u = d < best ? w : u;
                        best = std::min(best, d);
                    }
                    budget -= off[v + 1] - off[v];
                    if (best == n) continue;

                    // u には v を割り当てる。u からの次の距離は v の次点を使う。
                    int old = mate[u];
                    if (old >= 0) {
                        mate[old] = -1;
                        work[write++] = old;
                        if (write == capacity) write = 0;
                        ++waiting;
                    } else {
                        ++sent;
                        --free_count;
                    }
                    mate[u] = v;
                    mate[v] = u;
                    if (sent == limit || !free_count) return true;
                    dist[u] = next == n ? n : next + 1;
                }
            }
            return false;
        }

        // dir 側の次数 2 の頂点を、反対側の 2 頂点を結ぶ辺とみなす。
        // 全域木の親辺と子を組にすれば、各成分で外部に使えるのは残り 1 枠。
        template<class Amount>
        bool contract(Amount limit, Amount& sent, int dir) {
            std::vector<int> group(n, -1), q;
            q.reserve(n);
            int groups = 0;
            std::vector<int> sizes;
            sizes.reserve(n);
            for (int root = 0; root < n; ++root) {
                if (side[root] == dir || group[root] >= 0 || !degree[root]) continue;
                q.clear();
                q.push_back(root);
                group[root] = groups++;
                int sum = degree[root];
                for (int j = 0; j < int(q.size()); ++j) {
                    int u = q[j];
                    for (unsigned i = off[u]; i < off[u + 1]; ++i) {
                        int v = adj[i];
                        if (degree[v] != 2) continue;
                        int w = adj[off[v]] ^ adj[off[v] + 1] ^ u;
                        if (group[w] >= 0) continue;
                        // 木に取り込む辺の両端を縮約後の次数から引く。
                        sum += degree[w] - 2;
                        mate[v] = w;
                        mate[w] = v;
                        group[w] = group[root];
                        q.push_back(w);
                        if (++sent == limit) return true;
                    }
                }
                sizes.push_back(sum);
            }
            // 木に使わなかった頂点（閉路を作る辺も含む）を残し、成分を 1 頂点に縮約。
            q.clear();
            for (int v = 0; v < n; ++v) {
                if (side[v] == dir && mate[v] < 0 && degree[v]) q.push_back(v);
            }
            if (q.empty()) return true;
            Matching small(groups + int(q.size()));
            std::copy(sizes.begin(), sizes.end(), small.degree.begin());
            int id = groups;
            for (int v : q) {
                small.side[id] = 1;
                small.degree[id++] = degree[v];
            }
            small.init();
            id = groups;
            for (int v : q) {
                for (unsigned i = off[v]; i < off[v + 1]; ++i) small.add(id, group[adj[i]]);
                ++id;
            }
            bool done = small.solve(limit, sent, 1);
            // 各成分で選ばれた端点から根まで親辺の割り当てを反転する。
            id = groups;
            for (int v : q) {
                int g = small.mate[id++];
                if (g < 0) continue;
                unsigned i = off[v];
                while (group[adj[i]] != g) ++i;
                int u = adj[i];
                while (true) {
                    mate[v] = u;
                    std::swap(v, mate[u]);
                    if (v < 0) break;
                    u ^= adj[off[v]] ^ adj[off[v] + 1];
                }
            }
            return done;
        }

        // true は上限到達か最大性を確認済み。打ち切り時も mate は有効な組だけを持つ。
        template<class Amount>
        bool run(Amount limit, Amount& sent) {
            int twos[3] = {};
            for (int i = 0; i < n; ++i) {
                if (degree[i] == 2) ++twos[side[i] + 1];
            }
            int dir = twos[2] >= twos[0] ? 1 : -1;
            if (!adj.empty() && 20ULL * twos[dir + 1] >= adj.size())
                return contract(limit, sent, dir);
            return solve(limit, sent, dir);
        }
    };

    // 未構築で端の辺が各内点に 1 本ずつの二部網なら、元の辺列に直接書き戻せる。
    bool match_pending(int s, int t, Cap limit, Cap& sent, const std::vector<unsigned>& count) {
        int n = size();
        if (!pos_.empty() || count[s] < 8 || count[t] < 8 || count[s] + count[t] != unsigned(n - 2))
            return false;
        Matching g(n);
        for (const auto& e : pending_) {
            if (e.flow || !e.cap || e.from == e.to) return false;
            if (e.from != s && e.to != t) continue;
            int u = e.from == s ? e.to : e.from;
            if (e.cap != 1 || u == s || u == t || g.side[u]) return false;
            g.side[u] = e.from == s ? -1 : 1;
        }
        for (int u = 0; u < n; ++u) {
            if (u == s || u == t) continue;
            if (!g.side[u]) return false;
            g.degree[u] = int(count[u] - 1);
        }
        g.init();
        for (const auto& e : pending_) {
            if (e.from == s || e.to == t) continue;
            if (g.side[e.from] != -1 || g.side[e.to] != 1) return false;
            g.add(e.from, e.to);
        }
        bool done = g.run(limit, sent);
        for (auto& e : pending_) {
            if (e.from == s) e.flow = g.mate[e.to] != -1;
            else if (e.to == t) e.flow = g.mate[e.from] != -1;
            else if (g.mate[e.from] == e.to) {
                e.flow = 1;
                g.mate[e.from] = -2;  // 平行辺は最初の 1 本だけ。端の辺には対応済みと伝える。
            }
        }
        return done;
    }

    // 一般の残余網でも、端の条件が合えば長さ 3 の経路だけで初期フローを作る。
    Cap seed(int s, int t, Cap limit) {
        if (start_[s + 1] - start_[s] < 8 || start_[t + 1] - start_[t] < 8) return 0;
        for (int v : {s, t}) {
            unsigned i = start_[v];
            if (arcs_[v == s ? i : arcs_[i].rev].cap != 1) return 0;
        }
        Matching g(size());
        for (int v : {s, t}) {
            for (unsigned i = start_[v]; i < start_[v + 1]; ++i) {
                unsigned j = v == s ? i : arcs_[i].rev;
                int u = arcs_[i].to;
                if (arcs_[j].cap != 1 || u == s || u == t || g.side[u]) return 0;
                g.side[u] = v == s ? -1 : 1;
            }
        }
        auto visit = [&](auto fn) {
            for (unsigned i = start_[s]; i < start_[s + 1]; ++i) {
                int u = arcs_[i].to;
                for (unsigned j = start_[u]; j < start_[u + 1]; ++j) {
                    int v = arcs_[j].to;
                    if (g.side[v] == 1 && arcs_[j].cap) fn(u, v);
                }
            }
        };
        visit([&](int u, int v) { ++g.degree[u]; ++g.degree[v]; });
        g.init();
        visit([&](int u, int v) { g.add(u, v); });
        Cap sent = 0;
        g.run(limit, sent);
        auto push = [&](unsigned i) {
            --arcs_[i].cap;
            ++arcs_[arcs_[i].rev].cap;
        };
        for (unsigned i = start_[s]; i < start_[s + 1]; ++i) {
            int u = arcs_[i].to;
            if (g.mate[u] < 0) continue;
            push(i);
            for (unsigned j = start_[u]; j < start_[u + 1]; ++j) {
                if (arcs_[j].to == g.mate[u] && arcs_[j].cap) {
                    push(j);
                    break;
                }
            }
        }
        for (unsigned i = start_[t]; i < start_[t + 1]; ++i) {
            if (g.mate[arcs_[i].to] >= 0) push(arcs_[i].rev);
        }
        return sent;
    }

    struct Frame {
        int v;
        Cap room, sent;
    };

    Cap blocking_flow(int s, int t, Cap limit, int left, int right,
                      int* level, unsigned* cur, Frame* top) {
        *top = {s, limit, 0};
        for (;;) {
            int v = top->v;
            if (top->room) {
                // 最短路は必ず left から right に渡る。探索途中の次の層は使わない。
                int next = level[v] == left ? right : level[v] + 1;
                unsigned i = cur[v], last = start_[v + 1];
                for (; i < last; ++i) {
                    if (int(level[arcs_[i].to] == next) & int(arcs_[i].cap != 0)) break;
                }
                cur[v] = i;
                if (i < last) {
                    Arc& e = arcs_[i];
                    Cap d = std::min(top->room, e.cap);
                    if (e.to == t) {
                        e.cap -= d;
                        arcs_[e.rev].cap += d;
                        top->room -= d;
                        top->sent += d;
                    } else {
                        *++top = {e.to, d, 0};
                    }
                    continue;
                }
                level[v] = 0;
            }
            // この頂点が受け持つ複数の経路の増分をまとめて親に返す。
            Cap d = top->sent;
            if (v == s) return d;
            --top;
            if (d) {
                Arc& e = arcs_[cur[top->v]];
                e.cap -= d;
                arcs_[e.rev].cap += d;
                top->room -= d;
                top->sent += d;
            }
        }
    }

public:
    MaxFlow() : MaxFlow(0) {}
    MaxFlow(int n) : start_(std::size_t(n) + 1) { assert(n >= 0); }

    // 左側の各頂点について、最大マッチングでの右側の相手（なければ -1）を返す。
    static std::vector<int> bipartite_matching(
        int left, int right, const std::vector<std::pair<int, int>>& edges) {
        [[maybe_unused]] constexpr int inf = std::numeric_limits<int>::max();
        assert(left >= 0 && right >= 0 && left <= inf - 2 - right);
        assert(edges.size() <= unsigned(inf - left - right));
        Matching g(left + right);
        std::fill_n(g.side.begin(), left, -1);
        std::fill(g.side.begin() + left, g.side.end(), 1);
        for (auto [u, v] : edges) {
            assert(0 <= u && u < left && 0 <= v && v < right);
            ++g.degree[u];
            ++g.degree[left + v];
        }
        g.init();
        for (auto [u, v] : edges) g.add(u, left + v);
        int sent = 0;
        if (!g.run(std::min(left, right), sent)) {
            // 得られた組を初期流にし、同じ前処理を繰り返さずに Dinic で続きを解く。
            int s = left + right, t = s + 1;
            MaxFlow<int> net(t + 1);
            net.reserve(s + int(edges.size()));
            for (auto [u, v] : edges) net.add_edge(u, left + v);
            for (int u = 0; u < left; ++u) {
                int i = net.add_edge(s, u);
                if (g.mate[u] >= 0) net.change_edge(i, 1, 1);
            }
            for (int v = 0; v < right; ++v) {
                int i = net.add_edge(left + v, t);
                if (g.mate[left + v] >= 0) net.change_edge(i, 1, 1);
            }
            for (int i = 0; i < int(edges.size()); ++i) {
                auto [u, v] = edges[i];
                if (g.mate[u] != left + v) continue;
                net.change_edge(i, 1, 1);
                g.mate[u] = -1;  // 平行辺のうち 1 本だけに流す。
            }
            net.flow(s, t);
            for (int i = 0; i < int(edges.size()); ++i) {
                if (net.get_edge(i).flow) g.mate[edges[i].first] = left + edges[i].second;
            }
        }
        g.mate.resize(left);
        for (int& v : g.mate) if (v >= 0) v -= left;
        return std::move(g.mate);
    }

    int size() const { return int(start_.size() - 1); }
    int edge_count() const { return int(pos_.size() + pending_.size()); }

    void reserve(int m) {
        assert(m >= 0);
        if (m > edge_count()) pending_.reserve(m - pos_.size());
    }

    int add_edge(int from, int to, Cap cap = 1) {
        assert(0 <= from && from < size() && 0 <= to && to < size());
        assert(cap >= 0 && edge_count() < std::numeric_limits<int>::max());
        pending_.push_back({from, to, cap, 0});
        return edge_count() - 1;
    }

    // 両方向を独立した 2 辺に分け、逆向きの容量との加算を避ける。
    std::pair<int, int> add_undirected_edge(int u, int v, Cap cap = 1) {
        return {add_edge(u, v, cap), add_edge(v, u, cap)};
    }

    edge get_edge(int i) const {
        assert(0 <= i && i < edge_count());
        if (unsigned(i) >= pos_.size()) return pending_[i - pos_.size()];
        const Arc& a = arcs_[pos_[i]];
        const Arc& b = arcs_[a.rev];
        return {b.to, a.to, Cap(a.cap + b.cap), b.cap};
    }

    std::vector<edge> edges() const {
        std::vector<edge> result;
        result.reserve(edge_count());
        for (int i = 0; i < edge_count(); ++i) result.push_back(get_edge(i));
        return result;
    }

    void change_edge(int i, Cap new_cap, Cap new_flow) {
        assert(0 <= i && i < edge_count());
        assert(0 <= new_flow && new_flow <= new_cap);
        if (unsigned(i) < pos_.size()) {
            Arc& a = arcs_[pos_[i]];
            a.cap = new_cap - new_flow;
            arcs_[a.rev].cap = new_flow;
        } else {
            auto& e = pending_[i - pos_.size()];
            e.cap = new_cap;
            e.flow = new_flow;
        }
    }

    void reset() {
        for (unsigned i : pos_) {
            Arc& a = arcs_[i];
            Arc& b = arcs_[a.rev];
            a.cap += b.cap;
            b.cap = 0;
        }
        for (auto& e : pending_) e.flow = 0;
    }

    Cap flow(int s, int t) {
        return flow(s, t, std::numeric_limits<Cap>::max());
    }

    Cap flow(int s, int t, Cap limit) {
        assert(0 <= s && s < size() && 0 <= t && t < size() && s != t);
        if (limit <= 0) return 0;
        Cap total = 0;
        if (!pending_.empty()) {
            auto count = pending_degrees();
            if (match_pending(s, t, limit, total, count)) return total;
            build(std::move(count));
        }
        if (!total) total = seed(s, t, limit);
        if (total == limit) return total;
        int n = size();
        std::vector<int> level(n), q(n);
        std::vector<unsigned> cur(start_.size());
        std::vector<Frame> stack;
        while (total < limit) {
            std::fill(level.begin(), level.end(), 0);
            level[s] = 1;
            level[t] = -1;
            q[0] = s;
            q[n - 1] = t;
            Frontier a{0, 1, 1}, b{n - 1, n - 2, -1};
            for (;;) {
                int x = a.last - a.first, y = b.first - b.last;
                if (!x || !y) return total;
                if (x <= y ? expand<1>(a, q.data(), level.data())
                           : expand<-1>(b, q.data(), level.data())) break;
            }
            cur = start_;
            int depth = a.depth - b.depth;
            if (int(stack.size()) < depth) stack.resize(depth);
            total += blocking_flow(s, t, limit - total, a.depth, b.depth,
                                   level.data(), cur.data(), stack.data());
        }
        return total;
    }

    std::vector<bool> min_cut(int s) {
        assert(0 <= s && s < size());
        if (!pending_.empty()) build(pending_degrees());
        std::vector<bool> seen(size());
        std::vector<int> q;
        seen[s] = true;
        q.push_back(s);
        for (int p = 0; p < int(q.size()); ++p) {
            int v = q[p];
            for (unsigned i = start_[v]; i < start_[v + 1]; ++i) {
                const Arc& a = arcs_[i];
                if (a.cap && !seen[a.to]) {
                    seen[a.to] = true;
                    q.push_back(a.to);
                }
            }
        }
        return seen;
    }

    std::vector<int> cut_edges(int s) {
        auto side = min_cut(s);
        std::vector<int> ids;
        for (int i = 0; i < edge_count(); ++i) {
            auto e = get_edge(i);
            if (e.cap && side[e.from] && !side[e.to]) ids.push_back(i);
        }
        return ids;
    }
};

#endif // MaxFlow_HPP
