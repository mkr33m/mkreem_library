#include "../Graph/TwoSAT.hpp"
#include "../Graph/Graph.hpp"
#include <algorithm>
#include <cstdlib>
#include <random>
#include <utility>
#include <vector>

static void check(bool ok) {
    if (!ok) std::abort();
}

// 補助変数を使わず、元の変数への割当をすべて保持する。
struct Oracle {
    int n;
    std::vector<char> valid;

    explicit Oracle(int n) : n(n), valid(1 << n, 1) {}

    template<class Predicate>
    void require(Predicate pred) {
        for (int m = 0; m < (1 << n); ++m) {
            if (valid[m] && !pred(m)) valid[m] = 0;
        }
    }

    void verify(TwoSAT& sat) const {
        const bool ok = std::find(valid.begin(), valid.end(), 1) != valid.end();
        check(sat.size() == n && sat.satisfiable() == ok);
        const auto a = sat.answer();
        check(int(a.size()) == n && sat.satisfiable() == ok);
        if (!ok) return;
        int mask = 0;
        for (int i = 0; i < n; ++i) {
            check(a[i] == sat.value(i));
            if (a[i]) mask |= 1 << i;
        }
        check(valid[mask]);
    }
};

static bool bit(int mask, int i) {
    return (mask >> i) & 1;
}

// 2 変数で作れる 10 種類の節（単位節、恒真節を含む）の全部分集合。
static void exhaustive() {
    for (int subset = 0; subset < (1 << 10); ++subset) {
        TwoSAT sat(2);
        Oracle oracle(2);
        int k = 0;
        for (int x = 0; x < 4; ++x) for (int y = x; y < 4; ++y) {
            if (!bit(subset, k++)) continue;
            int i = x / 2, j = y / 2;
            bool f = x % 2, g = y % 2;
            sat.add_clause(i, f, j, g);
            oracle.require([&](int m) { return bit(m, i) == f || bit(m, j) == g; });
        }
        oracle.verify(sat);
    }
}

static void randomized() {
    std::mt19937 rng(21976);
    auto pick = [&](int n) { return int(rng() % n); };
    for (int t = 0; t < 2000; ++t) {
        int n = 1 + pick(8);
        TwoSAT sat(n);
        sat.reserve(pick(20));
        check(int(sat.answer().size()) == n);
        Oracle oracle(n);
        oracle.verify(sat);
        for (int step = 0; step < 16; ++step) {
            int i = pick(n), j = pick(n);
            bool f = pick(2), g = pick(2);
            switch (pick(7)) {
            case 0:
                sat.add_clause(i, f, j, g);
                oracle.require([&](int m) { return bit(m, i) == f || bit(m, j) == g; });
                break;
            case 1:
                sat.add_implication(i, f, j, g);
                oracle.require([&](int m) { return bit(m, i) != f || bit(m, j) == g; });
                break;
            case 2:
                sat.forbid(i, f, j, g);
                oracle.require([&](int m) { return bit(m, i) != f || bit(m, j) != g; });
                break;
            case 3:
                sat.set_value(i, f);
                oracle.require([&](int m) { return bit(m, i) == f; });
                break;
            case 4:
                sat.add_equal(i, j);
                oracle.require([&](int m) { return bit(m, i) == bit(m, j); });
                break;
            case 5:
                sat.add_xor(i, j);
                oracle.require([&](int m) { return bit(m, i) != bit(m, j); });
                break;
            default:
                std::vector<std::pair<int, bool>> literals(pick(12));
                for (auto& p : literals) p = {pick(n), pick(2)};
                sat.add_at_most_one(literals);
                oracle.require([&](int m) {
                    int count = 0;
                    for (auto [v, b] : literals) count += bit(m, v) == b;
                    return count <= 1;
                });
            }
            oracle.verify(sat);
        }
    }
}

// 伝播を複数回中断する規模で、閾値付近のランダム式も汎用 SCC と照合する。
static void differential() {
    std::mt19937 rng(7401);
    for (int t = 0; t < 500; ++t) {
        int n = 30 + rng() % 300, m = n * (80 + rng() % 51) / 100;
        TwoSAT sat(n);
        Graph<int> g(2 * n);
        std::vector<std::pair<int, int>> edges;
        for (int j = 0; j < m; ++j) {
            int a = rng() % (2 * n), b = rng() % (2 * n);
            sat.add_clause(a / 2, a % 2, b / 2, b % 2);
            g.add_directed_edge(a ^ 1, b);
            g.add_directed_edge(b ^ 1, a);
            edges.emplace_back(a, b);
        }
        const auto id = g.scc_ids().second;
        bool ok = true;
        for (int i = 0; i < n; ++i) if (id[2 * i] == id[2 * i + 1]) ok = false;
        check(sat.satisfiable() == ok);
        if (!sat.satisfiable()) continue;
        auto holds = [&](int v) { return sat.value(v / 2) == v % 2; };
        for (auto [a, b] : edges) check(holds(a) || holds(b));
    }
}

// 両方の試行が同じ経路に合流する。保留した節を含むコピーと再求解も検査。
static void shared_path() {
    for (int n : {31, 32, 33, 63, 64, 65, 1000}) {
        TwoSAT a(n);
        a.add_implication(0, false, 1, true);
        a.add_implication(0, true, 1, true);
        for (int i = 1; i + 1 < n; ++i) a.add_implication(i, true, i + 1, true);
        a.add_implication(n - 1, true, 1, true);
        auto b = a;
        check(a.satisfiable());
        for (int i = 1; i < n; ++i) check(a.value(i));
        b.set_value(n - 1, false);
        check(!b.satisfiable());
        a.set_value(0, !a.value(0));
        check(a.satisfiable());
    }
}

// 葉同士の禁止だけで高次数の中心を固定した場合と、単位節で固定した場合を比較する。
static void forced_star() {
    constexpr int n = 4099;
    TwoSAT star(n + 1);
    for (int i = 1; i < n; ++i) {
        if (i % 2) star.add_xor(0, i);
        else star.add_equal(0, i);
    }
    for (bool f : {false, true}) {
        auto a = star, b = star;
        a.forbid(1, f, 2, !f);
        b.set_value(0, f);
        b.add_clause(1, !f, 1, !f);
        check(a.satisfiable() && b.satisfiable());
        for (int i = 0; i < n; ++i) {
            check(a.value(i) == (i % 2 ? !f : f));
            check(b.value(i) == a.value(i));
        }
        // 判定後に加えた辺にも、以前の単位節を再び伝播する。
        bool old = b.value(n);
        b.add_implication(0, f, n, !old);
        check(b.satisfiable() && b.value(n) != old);
        b.set_value(n, old);
        check(!b.satisfiable());
    }
}

// 先頭 256 個の伝播先を残し、後ろの組は y、x の順に 2 周で確定する。
static void sparse_layers() {
    TwoSAT sat(1280);
    for (int i = 0; i < 256; ++i) sat.add_xor(i, i + 256);
    for (int x = 512; x < 768; x += 2) {
        int y = x + 1;
        sat.add_implication(x, false, y, true);
        sat.add_implication(x, true, y, true);
        sat.add_implication(y, true, 768, true);
    }
    sat.add_equal(769, 770);
    check(sat.satisfiable() && sat.value(768));
    for (int i = 0; i < 256; ++i) check(sat.value(i) != sat.value(i + 256));
    for (int y = 513; y < 768; y += 2) check(sat.value(y));
    check(sat.value(769) == sat.value(770));
    sat.add_xor(769, 770);
    check(!sat.satisfiable());
}

static void long_chain() {
    constexpr int n = 200000;
    TwoSAT sat(n);
    sat.reserve(n);
    for (int i = 1; i < n; ++i) sat.add_implication(i - 1, true, i, true);
    sat.set_value(0, true);
    check(sat.satisfiable());
    for (int i = 0; i < n; ++i) check(sat.value(i));
    sat.set_value(n - 1, false);
    check(!sat.satisfiable());
}

static void at_most_one() {
    constexpr int n = 20000;
    TwoSAT sat(n);
    std::vector<std::pair<int, bool>> lits;
    for (int i = 0; i < n; ++i) lits.emplace_back(i, true);
    sat.add_at_most_one(lits);
    sat.set_value(n / 2, true);
    check(sat.satisfiable() && sat.size() == n && sat.answer().size() == n);
    for (int i = 0; i < n; ++i) check(sat.value(i) == (i == n / 2));
    sat.set_value(0, true);
    check(!sat.satisfiable());
}

int main() {
    TwoSAT empty;
    empty.reserve(0);
    empty.add_at_most_one({});
    Oracle(0).verify(empty);
    exhaustive();
    randomized();
    differential();
    shared_path();
    forced_star();
    sparse_layers();
    long_chain();
    at_most_one();
}
