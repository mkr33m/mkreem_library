#ifndef TwoSAT_HPP
#define TwoSAT_HPP

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <limits>
#include <memory>
#include <stdexcept>
#include <utility>
#include <vector>

class TwoSAT {
    // to は先頭の行先。next は -1 で終端、非負なら 2 本目の行先、
    // -2 以下なら残りを格納した edges_ の添字を -2 - index で表す。
    struct Edge { int to, next; };
    static constexpr int limit = std::numeric_limits<int>::max();
    int n_ = 0;
    std::vector<Edge> head_;
    std::vector<Edge> edges_;
    std::vector<int> units_;
    std::vector<unsigned char> mark_;
    enum State { pending, sat, unsat } state_ = pending;

    int literal(int i, bool f) const {
        assert(0 <= i && i < n_);
        return 2 * i + f;
    }

    void link(int u, int v) {
        Edge& row = head_[u];
        if (row.next == -1) {
            row = {v, row.to};
        } else {
            edges_.push_back(row);
            row = {v, -1 - int(edges_.size())};
        }
    }

    static constexpr int batch = 64;
    std::pair<int, int> buf_[batch]{};
    int count_ = 0;

    void finish() {
        for (int i = 0; i < count_; ++i) {
            const auto [a, b] = buf_[i];
            if (a == b) {
                units_.push_back(a);
                continue;
            }
            link(a ^ 1, b);
            link(b ^ 1, a);
        }
        count_ = 0;
    }

    void clause(int a, int b) {
        if (a == (b ^ 1) || state_ == unsat) return;
        if (edges_.size() > limit - 2 * (batch + 1))
            throw std::length_error("TwoSAT: too many edges");
        state_ = pending;
        // 書き込み先を先読みし、節をまとめてグラフに反映する。
#if defined(__GNUC__) || defined(__clang__)
        __builtin_prefetch(&head_[a ^ 1], 1);
        __builtin_prefetch(&head_[b ^ 1], 1);
#endif
        buf_[count_++] = {a, b};
        if (count_ == batch) finish();
    }

    // 各リテラルの下位 2 ビットを試行ごとに使う。確定済みの真は 3。
    struct Trial {
        std::vector<int> queue;
        std::size_t pos;
        Edge edge;
        unsigned char bit;
    };

    void start(Trial& t, int v, unsigned char bit) {
        auto* m = mark_.data() + 2;
        t.queue.clear();
        t.queue.push_back(v);
        m[v] = bit;
        t.pos = 0;
        t.edge = head_[v];
        t.bit = bit;
    }

    // 高次数の頂点でも一方の試行が走り過ぎないよう辺単位で中断する。
    State advance(Trial& t, std::size_t budget) {
        auto* m = mark_.data() + 2;
        while (true) {
            while (t.edge.to != -1) {
                if (budget == 0) return pending;
                --budget;
                const auto [to, next] = t.edge;
                t.edge = next < -1 ? edges_[-2 - next] : Edge{next, -1};
                if (m[to ^ 1] & t.bit) return unsat;
                if (!(m[to] & t.bit)) {
#if defined(__GNUC__) || defined(__clang__)
                    __builtin_prefetch(&head_[to]);
#endif
                    m[to] |= t.bit;
                    t.queue.push_back(to);
                }
            }
            if (++t.pos == t.queue.size()) return sat;
            t.edge = head_[t.queue[t.pos]];
        }
    }

    // m[-1] = 3 は辺の終端、m[-2] = 0 は別配列に続く辺を表す番兵。
    // 確定済みの真へ向かう辺が 2 本以下で、ほかに出辺がなければ 3。
    static int ready(Edge e, const unsigned char* m) {
        return m[e.to] & m[std::max(-2, e.next)];
    }

    bool fix(int x, Trial& a, Trial& b) {
        auto* m = mark_.data() + 2;
        if (m[x] | m[x + 1]) return true;
        const int u = x + (head_[x].next != -1 && head_[x + 1].next == -1);
        if (ready(head_[u], m)) {
            m[u] = 3;
            return true;
        }
        if (ready(head_[u ^ 1], m)) {
            m[u ^ 1] = 3;
            return true;
        }
        // 矛盾せず閉じた真集合は確定できる。対偶により、残りから
        // 確定した偽へ向かう辺もない。両側を同じ辺数ずつ進めれば、
        // 捨てる側の仕事量も確定側の辺数 + O(1) で抑えられる。
        start(a, u, 1);
        start(b, u ^ 1, 2);
        for (;;) {
            State s = advance(a, 16);
            if (s == pending) {
                std::swap(a, b);
                continue;
            }
            if (s == unsat) {
                if (advance(b, std::numeric_limits<std::size_t>::max()) == unsat) return false;
                std::swap(a, b);
            }
            // 両試行が同じ頂点を訪れることもある。敗者を先に消す。
            for (int v : b.queue) m[v] = 0;
            for (int v : a.queue) m[v] = 3;
            return true;
        }
    }

    // 単位節からの一本道は、試行用のキューを経由せず直接たどる。
    bool force_units(Trial& a) {
        auto* m = mark_.data() + 2;
        // 分岐に達したら両ビットを立てて伝播する。終端では m[-1] で止まる。
        for (int v : units_) {
            while (!m[v]) {
                if (m[v ^ 1]) return false;
                if (head_[v].next != -1) {
                    start(a, v, 3);
                    if (advance(a, std::numeric_limits<std::size_t>::max()) == unsat) return false;
                    break;
                }
                m[v] = 3;
                v = head_[v].to;
            }
        }
        return true;
    }

    bool solve() {
        const int n = int(head_.size()) / 2;
        auto* m = mark_.data() + 2;
        m[-1] = 3;
        Trial a, b;
        if (!force_units(a)) return false;
        std::unique_ptr<int[]> todo(new int[n]);
        int count = 0;
        // 出辺のない側を真にし、未確定の変数だけを詰めて残す。
        for (int x = 0; x < 2 * n; x += 2) {
            if (m[x] | m[x + 1]) continue;
            const bool f = head_[x].to == -1, t = head_[x + 1].to == -1;
            m[x] = f * 3;
            m[x + 1] = (!f & t) * 3;
            todo[count] = x;
            count += !(f | t);
        }
        // 矛盾が早く見つかる場合に備え、先頭の一部だけ先に伝播する。
        const int first = std::min(count, 256);
        for (int i = 0; i < first; ++i)
            if (!fix(todo[i], a, b)) return false;

        // 先頭の処理済み部分を含むリスト長が前回の 3/4 未満の間だけ、軽い判定を繰り返す。
        // 先行した伝播で既に確定した変数は、その値を維持して取り除く。
        int prev = n;
        while (count > first && 4LL * count < 3LL * prev) {
            prev = count;
            count = first;
            for (int i = first; i < prev; ++i) {
                const int x = todo[i];
                const int f = ready(head_[x], m) | m[x];
                const int t = ready(head_[x + 1], m) | m[x + 1];
                m[x] = f & ~m[x + 1];
                m[x + 1] = t & ~m[x];
                todo[count] = x;
                count += (f | t) == 0;
            }
        }
        for (int i = first; i < count; ++i)
            if (!fix(todo[i], a, b)) return false;
        return true;
    }

public:
    TwoSAT() = default;
    explicit TwoSAT(int n) : n_(n) {
        if (n < 0 || n > limit / 2) throw std::length_error("TwoSAT: invalid size");
        head_.assign(2 * n, Edge{-1, -1});
    }

    int size() const { return n_; }

    void reserve(int m) {
        assert(m >= 0);
        edges_.reserve(std::size_t(m) * 2);
    }

    void add_clause(int i, bool f, int j, bool g) {
        clause(literal(i, f), literal(j, g));
    }

    void add_implication(int i, bool f, int j, bool g) {
        add_clause(i, !f, j, g);
    }

    void forbid(int i, bool f, int j, bool g) {
        add_clause(i, !f, j, !g);
    }

    void set_value(int i, bool f) { add_clause(i, f, i, f); }

    void add_equal(int i, int j) {
        add_implication(i, true, j, true);
        add_implication(j, true, i, true);
    }

    void add_xor(int i, int j) {
        add_clause(i, true, j, true);
        add_clause(i, false, j, false);
    }

    // 同じリテラルの重複も別々に数える。補助変数は外から見えない。
    void add_at_most_one(const std::vector<std::pair<int, bool>>& literals) {
        if (state_ == unsat) return;
        const auto k = literals.size();
        auto lit = [&](std::size_t i) { return literal(literals[i].first, literals[i].second); };
        if (k <= 4) {
            for (std::size_t i = 0; i < k; ++i)
                for (std::size_t j = 0; j < i; ++j) clause(lit(i) ^ 1, lit(j) ^ 1);
            return;
        }
        if (k - 3 > (limit - head_.size()) / 2) throw std::length_error("TwoSAT: too many variables");
        int next = int(head_.size());
        head_.resize(head_.size() + 2 * (k - 3), Edge{-1, -1});
        int prefix = lit(0);
        for (std::size_t i = 1; i + 2 < k; ++i) {
            const int v = lit(i);
            // 最初の i+1 個のいずれかが真なら next を真にする。
            clause(prefix ^ 1, v ^ 1);
            clause(prefix ^ 1, next);
            clause(v ^ 1, next);
            prefix = next;
            next += 2;
        }
        clause(prefix ^ 1, lit(k - 2) ^ 1);
        clause(prefix ^ 1, lit(k - 1) ^ 1);
        clause(lit(k - 2) ^ 1, lit(k - 1) ^ 1);
    }

    bool satisfiable() {
        if (state_ == pending) {
            finish();
            mark_.assign(head_.size() + 2, 0);
            state_ = solve() ? sat : unsat;
        }
        return state_ == sat;
    }

    bool value(int i) const {
        assert(state_ == sat && 0 <= i && i < n_);
        return mark_[2 * i + 3] == 3;
    }

    std::vector<bool> answer() const {
        std::vector<bool> result(n_);
        if (!mark_.empty()) {
            for (int i = 0; i < n_; ++i) result[i] = mark_[2 * i + 3] == 3;
        }
        return result;
    }
};

#endif // TwoSAT_HPP
