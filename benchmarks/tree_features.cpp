// g++ -std=c++17 -O3 -DNDEBUG benchmarks/tree_features.cpp -o bench && ./bench
#include "../Graph/CentroidDecomposition.hpp"
#include "../Graph/LCA.hpp"
#include "../Graph/VirtualTree.hpp"
#include <array>
#include <chrono>
#include <iostream>
#include <random>
#include <stdexcept>
#include <vector>

namespace {
template<class F>
long long measure(const char* label, F run) {
    using Clock = std::chrono::steady_clock;
    auto start = Clock::now();
    long long result = run();
    std::chrono::duration<double, std::milli> elapsed = Clock::now() - start;
    std::cout << label << ' ' << elapsed.count() << " ms  checksum " << result << '\n';
    return result;
}

void benchmark(bool chain) {
    constexpr int n = 200000, q = 1000000;
    std::cout << (chain ? "path" : "random") << " N=" << n << " Q=" << q << '\n';
    std::mt19937 rng(23672);
    Tree<> tree(n);
    for (int i = 1; i < n; ++i) tree.add_edge(i, chain ? i - 1 : int(rng() % i));
    tree.build();
    std::vector<std::array<int, 3>> queries(q);
    for (auto& query : queries) for (int& v : query) v = rng() % n;
    LCA lca(tree);

    // 同じダブリング表に対して旧判定式と新しい判定を比較。
    auto count = [&](const char* label, auto pred) {
        return measure(label, [&] {
            long long sum = 0;
            for (auto [u, v, p] : queries) sum += pred(u, v, p);
            return sum;
        });
    };
    auto baseline = count("lca(u, v) == u", [&](int u, int v, int) {
        return lca.lca(u, v) == u;
    });
    auto actual = count("is_ancestor", [&](int u, int v, int) {
        return lca.is_ancestor(u, v);
    });
    if (baseline != actual) throw std::runtime_error("ancestor mismatch");
    baseline = count("three distances", [&](int u, int v, int p) {
        return lca.get_dist(u, p) + lca.get_dist(p, v) == lca.get_dist(u, v);
    });
    actual = count("is_on_path", [&](int u, int v, int p) {
        return lca.is_on_path(u, v, p);
    });
    if (baseline != actual) throw std::runtime_error("path mismatch");

    HeavyLightDecomposition hld(tree);
    measure("for_each_path", [&] {
        long long sum = 0;
        for (const auto& query : queries)
            hld.for_each_path(query[0], query[1], [&](int l, int r) { sum += r - l; });
        return sum;
    });
    measure("centroid decomposition with distances", [&] {
        return CentroidDecomposition(tree).root();
    });
    measure("centroid decomposition without distances", [&] {
        return CentroidDecomposition(tree, false).root();
    });
    measure("virtual tree 1000 x 1000", [&] {
        VirtualTree vt;
        std::vector<int> keys(1000);
        long long sum = 0;
        for (int i = 0; i < q; i += 1000) {
            for (int j = 0; j < 1000; ++j) keys[j] = queries[i + j][0];
            vt.build(hld, keys);
            sum += vt.size();
        }
        return sum;
    });
}
} // namespace

int main() {
    benchmark(false);
    benchmark(true);
}
