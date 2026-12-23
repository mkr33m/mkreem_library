// g++ -std=c++17 -O3 -DNDEBUG -march=native benchmarks/graph_extensions.cpp -o /tmp/graph
// 旧版の比較時は次のコマンドでヘッダーを取り出し、上記に -DGRAPH_BENCH_BASELINE -I/tmp を追加する。
// git show a17cc4fec79696c0f9939bc70d2076f4de4d7247:Graph/Graph.hpp > /tmp/graph_baseline.hpp
#ifdef GRAPH_BENCH_BASELINE
#include "graph_baseline.hpp"
#else
#include "../Graph/Graph.hpp"
#include "../Graph/Lowlink.hpp"
#include "../Graph/BipartiteMatching.hpp"
#endif

#include <algorithm>
#include <chrono>
#include <iostream>
#include <numeric>
#include <random>
#include <vector>

using Clock = std::chrono::steady_clock;

template <class Run, class Prepare>
void bench(const char* name, Run run, Prepare prepare) {
    std::vector<double> times;
    long long checksum = 0;
    for (int i = 0; i < 5; ++i) {
        prepare();
        auto start = Clock::now();
        checksum += run();
        times.push_back(std::chrono::duration<double, std::milli>(Clock::now() - start).count());
    }
    std::sort(times.begin(), times.end());
    std::cout << name << " median_ms=" << times[2] << " checksum=" << checksum << '\n';
}

template <class Run>
void bench(const char* name, Run run) {
    bench(name, run, [] {});
}

int main() {
    constexpr int n = 100000, m = 400000;
    std::mt19937 rng(37);
    Graph<int> graph(n);
#ifndef GRAPH_BENCH_BASELINE
    BipartiteMatching matching(n, n);
#endif
    for (int i = 0; i < m; ++i) {
        int x = rng() % n, y = rng() % n, weight = rng() % 2;
        graph.add_edge(x, y, weight);
#ifndef GRAPH_BENCH_BASELINE
        matching.add_edge(x, y);
#endif
    }
    auto score = [](const auto& r) {
        return std::accumulate(r.first.begin(), r.first.end(), 0LL);
    };
    bench("BFS", [&] { return score(graph.BFS(0)); });
    bench("BFS01", [&] { return score(graph.BFS01(0)); });
    bench("Dijkstra/binary", [&] { return score(graph.Dijkstra(0)); });
#ifndef GRAPH_BENCH_BASELINE
    bench("Lowlink", [&] { return Lowlink(graph).component_count(); });
    bench("Kruskal", [&] { return graph.minimum_spanning_forest().cost; });
    auto copy = matching;
    bench("Hopcroft-Karp", [&] { return copy.max_matching(); }, [&] { copy = matching; });
    Graph<int> small(400);
    for (int i = 0; i < 8000; ++i) {
        int cost = rng() % 1000, y = rng() % 400, x = rng() % 400;
        small.add_directed_edge(x, y, cost);
    }
    bench("Warshall-Floyd/400", [&] {
        auto d = small.warshall_floyd();
        return std::accumulate(d.back().begin(), d.back().end(), 0LL);
    });
#else
    rng.discard(3 * 8000);
#endif
    // 広い重みでは両方向を独立に重み付けした 80 万本の有向辺で比較する。
    for (int u = 0; u < n; ++u)
        for (auto& e : graph[u]) e.cost = rng() % 100000000;
    bench("Dijkstra/wide", [&] { return score(graph.Dijkstra(0)); });
}
