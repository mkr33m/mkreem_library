#include "../Others/macros.hpp"
#include "../DataStructure/RerootingDP.hpp"
#undef all
#include "../Graph/LCA.hpp"
#include "../Graph/TreeDoubling.hpp"

#include <algorithm>
#include <cstdlib>
#include <functional>
#include <iostream>
#include <limits>
#include <random>
#include <string>
#include <utility>
#include <vector>

namespace {

void check(bool ok, int line) {
    if (!ok) {
        std::cerr << "RerootingDP failure on line " << line << '\n';
        std::abort();
    }
}
#define CHECK(expr) check((expr), __LINE__)

using G = Graph<int>;
using Edge = G::Edge;
using std::string;

// 根から直接たどり直す。親辺だけを飛ばし、残りは隣接リスト順に文字列化する。
string encode(const G& g, int v, int parent = -1) {
    string s = "(" + std::to_string(v);
    for (const auto& e : g[v]) {
        if (e.to != parent)
            s += ":" + std::to_string(e.cost) + encode(g, e.to, v);
    }
    return s + ")";
}

std::vector<int> parents(const G& g, int root) {
    std::vector<int> p(g.size(), -2);
    auto visit = [&](auto&& self, int v, int prev) -> void {
        p[v] = prev;
        for (const auto& e : g[v])
            if (e.to != prev) self(self, e.to, v);
    };
    if (g.size()) visit(visit, root, -1);
    for (int i = 0; i < g.size(); ++i)
        if (p[i] == -2) visit(visit, i, -1);
    return p;
}

void check_order(const G& g, int root) {
    const RerootingDP dp(g, std::plus<string>{},
        [](const string& s, int from, int to, const Edge& e) {
            CHECK(from == e.to && to == e.from);
            return ":" + std::to_string(e.cost) + s;
        },
        [](const string& s, int v) { return "(" + std::to_string(v) + s + ")"; },
        string{}, root);
    CHECK(dp.size() == g.size());
    CHECK(dp.empty() == (g.size() == 0));
    CHECK(dp.get_root() == (g.size() ? root : -1));
    CHECK(&dp.all() == &dp.ans && &dp.answers() == &dp.ans);
    CHECK(std::vector<string>(dp.begin(), dp.end()) == dp.ans);
    auto p = parents(g, root);
    for (int v = 0; v < g.size(); ++v) {
        CHECK(dp.get_parent(v) == p[v]);
        CHECK(dp.get(v) == encode(g, v));
        CHECK(dp[v] == dp.get(v));
        CHECK(dp.subtree(v) == encode(g, v, p[v]));
        CHECK(dp.bottom_up_dp[v] == dp.subtree(v));
        if (p[v] != -1) CHECK(dp.outside(v) == encode(g, p[v], v));
        for (const auto& e : g[v]) {
            int u = e.to;
            auto a = encode(g, v, u), b = encode(g, u, v);
            CHECK(dp.side(v, u) == a && dp.exclude(v, u) == a);
            auto sides = dp.both_sides(v, u);
            CHECK(sides.first == a && sides.second == b);
            CHECK(dp.contribution(v, u) == ":" + std::to_string(e.cost) + b);
        }
    }
}

template<class Policy, class Op>
void check_policy(const G& g, int root, Policy policy, Op op, int id) {
    // 同じ寄与が何度も現れる。最大・最小の片方を取り除いた場合も検査する。
    auto edge = [](int x, const Edge& e) { return x + e.cost % 3; };
    auto vertex = [op](int x, int v) { return op(x, v % 5); };
    RerootingDP dp(g, policy, edge, vertex, id, root);
    auto solve = [&](auto&& self, int v, int p) -> int {
        int x = id;
        for (const auto& e : g[v])
            if (e.to != p) x = op(x, edge(self(self, e.to, v), e));
        return vertex(x, v);
    };
    for (int v = 0; v < g.size(); ++v) {
        CHECK(dp[v] == solve(solve, v, -1));
        for (const auto& e : g[v])
            CHECK(dp.side(v, e.to) == solve(solve, v, e.to));
    }
}

void check_policies(const G& g, int root) {
    auto add = std::plus<int>{};
    check_policy(g, root, rerooting_sum<int>(), add, 0);
    check_policy(g, root, rerooting_xor<int>(), std::bit_xor<int>{}, 0);
    check_policy(g, root, rerooting_group(add, std::negate<int>{}), add, 0);
    check_policy(g, root, rerooting_commutative(add), add, 0);
    check_policy(g, root, rerooting_max<int>(),
                 [](int a, int b) { return std::max(a, b); }, std::numeric_limits<int>::lowest());
    check_policy(g, root, rerooting_min<int>(),
                 [](int a, int b) { return std::min(a, b); }, std::numeric_limits<int>::max());
}

void random_tests() {
    std::mt19937 rng(703041);
    for (int it = 0; it < 240; ++it) {
        int n = it % 24;
        int root = n ? rng() % n : 0;
        G g(n);
        for (int v = 1; v < n; ++v) {
            if (it % 3 && rng() % 4 == 0) continue;
            g.add_edge(v, rng() % v);
        }
        for (int v = 0; v < n; ++v) {
            std::shuffle(g[v].begin(), g[v].end(), rng);
            for (auto& e : g[v]) e.cost = v * 100 + e.to;
        }
        check_order(g, root);
        check_policies(g, root);
    }
}

// 頂点 DP は (距離和, 頂点数) の構造体、辺の寄与は pair。
struct Value {
    long long sum;
    int size;
    Value(long long sum, int size) : sum(sum), size(size) {}
};

void check_built_tree() {
    Tree<int> t(9, 6);
    t.add_edge(1, 2, 4);
    t.add_edge(1, 0, 5);
    t.add_edge(1, 3, 7);
    t.add_edge(6, 0, 3);
    t.add_edge(6, 8, 4);
    t.add_edge(7, 0, 1);
    t.add_edge(3, 4, 8);
    t.add_edge(3, 5, 0);
    t.build();
    check_order(t, 0);
    LCA<int> lca(t);
    const TreeDoubling<> jump(t);
    using Pair = std::pair<long long, int>;
    const auto dp = make_rerooting_dp<Value>(t,
        [](Pair a, Pair b) { return Pair{a.first + b.first, a.second + b.second}; },
        [](Value x, const Edge& e) { return Pair{x.sum + 1LL * e.cost * x.size, x.size}; },
        [](Pair x, int) { return Value{x.first, x.second + 1}; },
        Pair{}, rerooting_built_tree);
    CHECK(dp.get_root() == t.get_root());
    for (int v = 0; v < t.size(); ++v) {
        CHECK(dp.get_parent(v) == t.get_parent(v));
        CHECK(dp.subtree(v).size == t.get_size(v));
        for (int r = 0; r < t.size(); ++r) {
            auto p = parents(t, r);
            long long sum = 0;
            int size = 0;
            for (int u = 0; u < t.size(); ++u) {
                int w = u;
                long long dist = 0;
                while (w != -1 && w != v) {
                    for (const auto& e : t[w])
                        if (e.to == p[w]) dist += e.cost;
                    w = p[w];
                }
                if (w == v) {
                    ++size;
                    sum += dist;
                }
            }
            auto a = dp.subtree(v, r, lca);
            auto b = dp.subtree(v, r, jump);
            CHECK(a.sum == sum && b.sum == sum && a.size == size && b.size == size);
        }
        for (const auto& e : t[v]) {
            auto x = dp.side(e.to, v);
            auto y = dp.contribution(v, e.to);
            CHECK(y.first == x.sum + 1LL * x.size * e.cost && y.second == x.size);
        }
    }
}

void check_rebuild() {
    G g(4);
    g.add_edge(0, 1);
    g.add_edge(1, 2);
    std::vector<int> w{1, 2, 3, 4};
    RerootingDP dp(g, std::plus<int>{}, [](int x, const Edge&) { return x; },
                   [&](int x, int v) { return x + w[v]; }, 0);
    CHECK(dp.ans == std::vector<int>({6, 6, 6, 4}));
    g.add_edge(1, 3);
    w[1] = 12;
    dp.rebuild();
    CHECK(dp.ans == std::vector<int>(4, 20));
    CHECK(dp.subtree(1) == 19 && dp.outside(1) == 1);
    const RerootingDP parity(g, std::not_equal_to<bool>{},
        [](bool x, const Edge&) { return x; }, [](bool x, int) { return !x; }, false);
    CHECK(!parity[0] && parity.side(0, 1) && parity.outside(1));
    const RerootingDP bits(g, rerooting_commutative(std::bit_xor<bool>{}),
        [](bool x, const Edge&) { return x; }, [](bool x, int) { return !x; }, false);
    CHECK(bits.all() == parity.all() && bits.side(1, 2));
}

void check_counts(const G& g, int root) {
    int merges = 0, edges = 0, vertices = 0, leaves = 0;
    for (int i = 0; i < g.size(); ++i) leaves += g[i].size() == 1;
    RerootingDP dp(g,
        [&](int a, int b) { ++merges; return a + b; },
        [&](int x, const Edge&) { ++edges; return x; },
        [&](int x, int) { ++vertices; return x + 1; }, 0, root);
    const int n = g.size();
    CHECK(merges == n + 2 * leaves - 6);
    CHECK(edges == 2 * (n - 1));
    CHECK(vertices == 3 * n - 2);
    for (int v = 0; v < n; ++v) {
        CHECK(dp[v] == n);
        for (const auto& e : g[v])
            CHECK(dp.side(v, e.to) + dp.side(e.to, v) == n);
    }
}

void large_tests() {
    constexpr int n = 200000;
    for (bool star : {false, true}) {
        G g(n);
        for (int v = 1; v < n; ++v) g.add_edge(star ? 0 : v - 1, v);
        check_counts(g, n / 2);
        const RerootingDP dp(g, rerooting_max<long long>(),
            [](long long x, const Edge&) { return x + 1000000000LL; },
            [](long long x, int) { return x; }, 0LL);
        for (int v = 0; v < n; ++v) {
            int d = star ? 1 + (v != 0) : std::max(v, n - 1 - v);
            CHECK(dp[v] == 1000000000LL * d);
        }
    }
}

} // namespace

int main() {
    G g(2);
    g.add_edge(0, 1);
    check_counts(g, 0);
    G mixed(8);
    for (int v = 1; v < mixed.size(); ++v) mixed.add_edge((v - 1) / 2, v);
    for (int v = 0; v < mixed.size(); ++v) check_counts(mixed, v);
    random_tests();
    check_built_tree();
    check_rebuild();
    large_tests();
}
