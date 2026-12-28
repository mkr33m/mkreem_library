// g++ -std=c++17 -I"$ACL_INCLUDE_DIR" -O3 -DNDEBUG benchmarks/min_cost_flow.cpp -o bench
// 前半はグラフ構築から flow / slope が返るまで、後半は費用行列から割当の復元まで。
#include "../Graph/Assignment.hpp"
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

using Matrix = std::vector<std::vector<int>>;
using AssignmentResult = std::pair<long long, std::vector<int>>;

AssignmentResult assign_by_flow(const Matrix& a) {
    const int n = int(a.size()), s = 2 * n, t = s + 1;
    MinCostFlow<int, long long> graph(t + 1);
    graph.reserve(n * n + 2 * n);
    for (int i = 0; i < n; ++i) {
        graph.add_edge(s, i, 1, 0);
        graph.add_edge(n + i, t, 1, 0);
    }
    for (int i = 0; i < n; ++i)
        for (int j = 0; j < n; ++j) graph.add_edge(i, n + j, 1, a[i][j]);
    auto [flow, cost] = graph.flow(s, t, n);
    if (flow != n) throw std::runtime_error("incomplete assignment");
    std::vector<int> col(n, -1);
    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < n; ++j) {
            if (graph.get_edge(2 * n + i * n + j).flow) {
                col[i] = j;
                break;
            }
        }
    }
    return {cost, std::move(col)};
}

void benchmark_assignment(const char* name, const Matrix& a) {
    const int n = int(a.size());
    const long long expected = assign_by_flow(a).first;
    auto measure_batch = [&](bool flow, int count) {
        std::vector<AssignmentResult> answers(count);
        const auto start = Clock::now();
        for (auto& ans : answers) ans = flow ? assign_by_flow(a) : min_cost_assignment(a);
        const auto elapsed = Clock::now() - start;
        // 同じ費用の最適解が複数あり得る。計測後、毎回の割当を検査する。
        for (const auto& [cost, col] : answers) {
            if (int(col.size()) != n || cost != expected) throw std::runtime_error(name);
            long long sum = 0;
            std::vector<bool> used(n);
            for (int i = 0; i < n; ++i) {
                int j = col[i];
                if (j < 0 || j >= n || used[j]) throw std::runtime_error(name);
                used[j] = true;
                sum += a[i][j];
            }
            if (sum != cost) throw std::runtime_error(name);
        }
        return std::chrono::duration<double, std::milli>(elapsed).count();
    };
    // 短時間で解ける行列では計測単位を大きくし、1 回当たりの中央値を出す。
    int reps[2] = {1, 1};
    for (int id = 0; id < 2; ++id) {
        while (reps[id] < 1024 && measure_batch(id == 0, reps[id]) < 2) reps[id] *= 2;
    }
    std::array<double, 5> ms[2];
    for (int round = 0; round < 5; ++round) {
        for (int j = 0; j < 2; ++j) {
            int id = (round + j) % 2;
            ms[id][round] = measure_batch(id == 0, reps[id]) / reps[id];
        }
    }
    for (auto& series : ms) std::sort(series.begin(), series.end());
    std::cout << name << ',' << n << ',' << expected << ',' << ms[0][2] << ','
              << ms[1][2] << ',' << ms[0][2] / ms[1][2] << '\n';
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

    std::cout << std::setprecision(6) << "matrix,n,cost,min_cost_flow_ms,assignment_ms,speedup\n";
    constexpr int n = 256;
    Matrix a(n, std::vector<int>(n));
    std::mt19937 gen(391);
    for (auto& row : a) for (int& x : row) x = gen() % 1000000001;
    benchmark_assignment("random", a);
    for (auto& row : a) std::fill(row.begin(), row.end(), 7);
    benchmark_assignment("equal", a);
    std::vector<int> row_cost(n), col_cost(n);
    for (int& x : row_cost) x = gen() % 100000;
    for (int& x : col_cost) x = gen() % 100000;
    for (int i = 0; i < n; ++i)
        for (int j = 0; j < n; ++j) a[i][j] = row_cost[i] + col_cost[j];
    benchmark_assignment("additive", a);
    for (int i = 0; i < n; ++i)
        for (int j = 0; j < n; ++j) a[i][j] = (i + 1) * (j + 1);
    benchmark_assignment("product", a);
    for (int i = 0; i < n; ++i)
        for (int j = 0; j < n; ++j) a[i][j] = (i - j) * (i - j);
    a[n - 1][n - 1] = 9; // 右下の 2 × 2 だけが Monge 条件を破り、対角割当も最適でなくなる。
    benchmark_assignment("near_monge", a);
}
