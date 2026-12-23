// g++ -O3 -DNDEBUG -std=c++17 benchmarks/connectivity_geometry.cpp
#include "../Graph/Graph.hpp"
#include "../Graph/OfflineDynamicConnectivity.hpp"
#include "../Geometry/geometry_integer.hpp"
#include <chrono>
#include <cmath>
#include <iostream>
#include <random>

template <class F>
long long measure(const char* name, F f) {
    auto start = std::chrono::steady_clock::now();
    long long ans = f();
    using Ms = std::chrono::duration<double, std::milli>;
    std::cout << name << " " << Ms(std::chrono::steady_clock::now() - start).count()
              << " ms, checksum " << ans << '\n';
    return ans;
}

int main() {
    constexpr int n = 200000;
    std::mt19937 rng(42);
    Graph<> g(n);
    for (int v = 1; v < n; ++v) {
        g.add_directed_edge(v - 1, v);
        if (v % 4) g.add_directed_edge(v, v - 1);
    }
    for (int i = 0; i < 2 * n; ++i) {
        int u = rng() % n, v = rng() % n;
        g.add_directed_edge(std::min(u, v), std::max(u, v));
    }
    auto count = measure("SCC ids", [&] { return g.scc_ids().first; });
    if (count != n / 4) return 1;
    count = measure("SCC + DAG", [&] {
        auto s = g.scc();
        long long edges = 0;
        for (const auto& row : s.dag) edges += row.size();
        return edges;
    });
    if (count < n / 4 - 1) return 1;

    // 同じ辺の追加と削除を繰り返し、答えを閉形式で確認できる列。
    OfflineDynamicConnectivity dc(n);
    for (int i = 1; i < n; ++i) {
        dc.add_edge(i - 1, i);
        dc.query_size(0);
    }
    for (int i = 1; i < n; ++i) {
        dc.remove_edge(i, i - 1);
        dc.query_size(n - 1);
    }
    if (measure("Connectivity", [&] {
        long long sum = 0;
        for (auto ans : dc.solve()) sum += ans;
        return sum;
    }) != 1LL * n * n - 1) return 1;

    geom_int::Polygon hull, points;
    for (long long i = -512; i <= 512; ++i) hull.push_back({i, i * i});
    for (int i = 0; i < 50000; ++i)
        points.push_back({int(rng() % 1200) - 600, int(rng() % 300000)});
    long long linear = measure("Polygon", [&] {
        long long hits = 0;
        for (auto v : points) hits += geom_int::contains(hull, v);
        return hits;
    });
    return linear != measure("Convex", [&] {
        long long hits = 0;
        for (auto v : points) hits += geom_int::convex_contains(hull, v);
        return hits;
    });
}
