// g++ -std=c++17 -O3 -DNDEBUG -Iac-library benchmarks/min_cost_flow.cpp -o bench
// 入力を共有し、グラフ構築から flow / slope が返るまでを計測する。
#include "../Graph/MinCostFlow.hpp"
#include <atcoder/mincostflow.hpp>
#include <algorithm>
#include <array>
#include <chrono>
#include <iomanip>
#include <iostream>
#include <random>
#include <stdexcept>
#include <utility>
#include <vector>

namespace {
using Clock = std::chrono::steady_clock;
using Result = std::pair<int, long long>;
struct Edge {
    int from, to, cap, cost;
};
struct Input {
    int n, limit;
    std::vector<Edge> edges;
};

template<class Solver>
auto build(const Input& in) {
    Solver graph(in.n);
    for (auto e : in.edges) graph.add_edge(e.from, e.to, e.cap, e.cost);
    return graph;
}

template<class Solver>
double measure(const Input& in, bool slope, const std::vector<Result>& expected) {
    const auto start = Clock::now();
    auto graph = build<Solver>(in);
    Clock::time_point end;
    if (slope) {
        const auto ans = graph.slope(0, in.n - 1, in.limit);
        end = Clock::now();
        if (ans != expected) throw std::runtime_error("slope mismatch");
    } else {
        const auto ans = graph.flow(0, in.n - 1, in.limit);
        end = Clock::now();
        if (ans != expected.back()) throw std::runtime_error("flow mismatch");
    }
    return std::chrono::duration<double, std::milli>(end - start).count();
}

void benchmark(const char* name, const Input& in, bool slope = false) {
    using ACL = atcoder::mcf_graph<int, long long>;
    using Solver = MinCostFlow<int, long long>;
    const auto expected = build<ACL>(in).slope(0, in.n - 1, in.limit);
    std::array<double, 5> acl{}, own{};
    // 両方の初回を捨てて実行順を交代し、5 回の中央値を比べる。
    for (int round = 0; round <= 5; ++round) {
        for (int j = 0; j < 2; ++j) {
            const bool ref = (round + j) % 2;
            const auto ms = ref ? measure<ACL>(in, slope, expected)
                                : measure<Solver>(in, slope, expected);
            if (round) (ref ? acl : own)[round - 1] = ms;
        }
    }
    std::sort(acl.begin(), acl.end());
    std::sort(own.begin(), own.end());
    const auto [flow, cost] = expected.back();
    std::cout << name << ',' << in.n << ',' << in.edges.size() << ',' << flow << ',' << cost
              << ',' << acl[2] << ',' << own[2] << ',' << acl[2] / own[2] << '\n';
}

Input bipartite(int n, int degree, int k) {
    std::mt19937 rng(947);
    Input in{2 * n + 2, n * k, {}};
    const int t = in.n - 1;
    if (k > 1) in.edges.push_back({0, t, n * k, 1000000000});
    for (int i = 0; i < n; ++i) {
        in.edges.push_back({0, i + 1, k, 0});
        in.edges.push_back({n + i + 1, t, k, 0});
    }
    // 疎な場合も対角辺を入れて完全マッチングを保証する。
    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < degree; ++j) {
            int col = degree == n ? j : (j == 0 ? i : int(rng() % n));
            in.edges.push_back({i + 1, n + col + 1, 1, int(rng() % 1000000001)});
        }
    }
    return in;
}
} // namespace

int main() {
    std::cout << std::fixed << std::setprecision(3)
              << "case,n,m,flow,cost,acl_ms,min_cost_flow_ms,speedup\n";
    benchmark("assignment_sparse", bipartite(512, 16, 1));
    benchmark("assignment_dense", bipartite(256, 256, 1));
    benchmark("practice2_e", bipartite(50, 50, 25));

    Input paths{2050, 2048, {}};
    for (int i = 1; i <= paths.limit; ++i) {
        paths.edges.push_back({0, i, 1, 0});
        paths.edges.push_back({i, paths.n - 1, 1, 7});
    }
    benchmark("slope_equal", paths, true);
    for (auto& e : paths.edges) if (e.from) e.cost = e.from * 733 % paths.limit;
    benchmark("slope_distinct", paths, true);

    std::mt19937 rng(1483);
    Input sparse{4098, 128, {}};
    for (int i = 1; i <= sparse.limit; ++i) {
        sparse.edges.push_back({0, i, 1, 0});
        sparse.edges.push_back({sparse.n - 1 - i, sparse.n - 1, 1, 0});
    }
    for (int i = 0; i < 32768; ++i) {
        int u = 1 + rng() % 4096, v = 1 + rng() % 4096;
        sparse.edges.push_back({u, v, int(1 + rng() % 8), int(rng() % 10000)});
    }
    benchmark("sparse", sparse);

    Input chain{200000, 1000000, {}};
    for (int i = 1; i < chain.n; ++i) chain.edges.push_back({i - 1, i, chain.limit, 1});
    benchmark("chain", chain);
}
