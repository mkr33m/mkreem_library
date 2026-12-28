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

    // 辺の追加後、最初の探索時にだけ残余グラフを CSR にまとめる。
    // 既存の流量と、追加順の辺番号はそのまま引き継ぐ。
    void build() {
        if (pending_.empty()) return;
        int m = edge_count();
        std::vector<unsigned> end(start_.size());
        for (const auto& e : pending_) {
            ++end[e.from];
            ++end[e.to];
        }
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

    // 始点側と終点側の隣接頂点が重複せず、端の残余容量が全て 1 の場合。
    // s→左→右→t の部分だけで初期フローを作る。他の辺は後段の Dinic で扱う。
    Cap seed(int s, int t, Cap limit, int* label, unsigned* port, int* q) {
        if (start_[s + 1] - start_[s] < 8 || start_[t + 1] - start_[t] < 8) return 0;
        // label は左側が -1、右側が正、その他が 0。
        for (int v : {s, t}) {
            for (unsigned i = start_[v]; i < start_[v + 1]; ++i) {
                unsigned j = v == s ? i : arcs_[i].rev;
                int u = arcs_[i].to;
                if (arcs_[j].cap != 1 || u == s || u == t || label[u]) return 0;
                label[u] = v == s ? -1 : 1;
                if (v == t) port[u] = j;
            }
        }
        constexpr unsigned none = ~0u;
        int n = size();
        std::vector<unsigned> mate(n, none);
        Cap sent = 0;
        std::vector<int> unmatched;
        for (unsigned i = start_[s]; i < start_[s + 1]; ++i) {
            int u = arcs_[i].to;
            for (unsigned j = start_[u]; j < start_[u + 1]; ++j) {
                int v = arcs_[j].to;
                if (label[v] == 1 && mate[v] == none && arcs_[j].cap) {
                    mate[u] = mate[v] = j;
                    ++sent;
                    break;
                }
            }
            if (sent == limit) break;
            if (mate[u] == none && start_[u + 1] - start_[u] > 1) unmatched.push_back(u);
        }
        // 右側の空きまでの交互路の長さを再計算。走査量を制限し、全体で O(n+m) に抑える。
        for (int phase = 0; phase < 16 && !unmatched.empty() && sent < limit; ++phase) {
            int tail = 0;
            for (unsigned i = start_[t]; i < start_[t + 1]; ++i) {
                int v = arcs_[i].to;
                label[v] = mate[v] == none ? 1 : n;
                if (mate[v] == none && start_[v + 1] - start_[v] > 1) q[tail++] = v;
            }
            for (int p = 0; p < tail; ++p) {
                int v = q[p];
                for (unsigned i = start_[v]; i < start_[v + 1]; ++i) {
                    int u = arcs_[i].to;
                    if (label[u] != -1 || mate[u] == none || !arcs_[arcs_[i].rev].cap) continue;
                    int w = arcs_[mate[u]].to;
                    if (label[w] == n) {
                        label[w] = label[v] + 1;
                        q[tail++] = w;
                    }
                }
            }
            if (!tail) break;
            long long budget = edge_count() / 2;
            while (budget > 0 && !unmatched.empty() && sent < limit) {
                int u = unmatched.back();
                unmatched.pop_back();
                // 最も近い候補に割り当て、その相手を次に処理。次点から距離を更新する。
                int best = n, second = n;
                unsigned edge_id = none;
                for (unsigned i = start_[u]; i < start_[u + 1]; ++i) {
                    int d = label[arcs_[i].to];
                    if (d <= 0 || !arcs_[i].cap) continue;
                    if (d < best) {
                        second = best;
                        best = d;
                        edge_id = i;
                    } else if (d < second) second = d;
                }
                budget -= start_[u + 1] - start_[u];
                if (edge_id == none) continue;
                int v = arcs_[edge_id].to;
                if (mate[v] == none) {
                    ++sent;
                } else {
                    int w = arcs_[arcs_[mate[v]].rev].to;
                    mate[w] = none;
                    unmatched.push_back(w);
                }
                mate[u] = mate[v] = edge_id;
                label[v] = second == n ? n : second + 1;
            }
        }
        // 探索の打ち切り時も、実際に組になった経路だけを残余グラフに反映する。
        for (unsigned i = start_[s]; i < start_[s + 1]; ++i) {
            unsigned j = mate[arcs_[i].to];
            if (j == none) continue;
            for (unsigned k : {i, j, port[arcs_[j].to]}) {
                --arcs_[k].cap;
                ++arcs_[arcs_[k].rev].cap;
            }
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
        build();
        int n = size();
        std::vector<int> level(n), q(n);
        std::vector<unsigned> cur(start_.size());
        std::vector<Frame> stack;
        Cap total = seed(s, t, limit, level.data(), cur.data(), q.data());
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
        build();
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
