// g++ -std=c++17 -O3 -DNDEBUG tests/perf_CentroidDecomposition.cpp -o centroid
// ./centroid             小さい木で愚直解と比較
// ./centroid --bench     構築（距離表あり・なし）と祖先列挙を個別に計測
#include "../Graph/CentroidDecomposition.hpp"
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <iostream>
#include <numeric>
#include <random>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace {
void check(bool ok) {
    if (!ok) throw std::logic_error("centroid decomposition mismatch");
}

// 小さい木では候補を順に取り除き、全ての枝が半分以下になるか直接調べる。
void compare(const Tree<long long>& tree) {
    int n = tree.size();
    CentroidDecomposition cd(tree), compact(tree, false);
    check(cd.has_distances() && !compact.has_distances() && cd.order() == compact.order());
    std::vector<bool> removed(n);
    auto walk = [&](auto&& self, int v, int p, long long dist, auto& visit) -> int {
        visit(v, dist);
        int count = 1;
        for (const auto& e : tree[v])
            if (e.to != p && !removed[e.to])
                count += self(self, e.to, v, dist + e.cost, visit);
        return count;
    };
    int next = 0;
    auto split = [&](auto&& self, int start, int parent, int depth) -> void {
        std::vector<int> vertices;
        auto collect = [&](int v, long long) { vertices.push_back(v); };
        int total = walk(walk, start, -1, 0, collect);
        for (int c : vertices) {
            int largest = 0;
            auto ignore = [](int, long long) {};
            for (const auto& e : tree[c])
                if (!removed[e.to])
                    largest = std::max(largest, walk(walk, e.to, c, 0, ignore));
            if (largest > total / 2) continue;
            // 重心が二つなら start 側が先に現れる。
            for (const auto* obj : {&cd, &compact}) {
                check(obj->vertex_at(next) == c && obj->parent(c) == parent);
                check(obj->depth(c) == depth && obj->component_size(c) == total);
                check(obj->component_range(c) == std::make_pair(next, next + total));
            }
            auto verify = [&](int v, long long dist) {
                check(cd.distance_to_ancestor(v, c) == dist);
            };
            walk(walk, c, -1, 0, verify);
            ++next;
            removed[c] = true;
            for (const auto& e : tree[c])
                if (!removed[e.to]) self(self, e.to, c, depth + 1);
            return;
        }
        check(false);
    };
    if (n) split(split, 0, -1, 0);
    check(next == n);
    for (int v = 0; v < n; ++v) {
        int expected = v, child = -1;
        cd.for_each_ancestor(v, [&](int c, long long dist, int branch) {
            check(c == expected && branch == child && dist == cd.distance_to_ancestor(v, c));
            child = c;
            expected = cd.parent(c);
        });
        check(expected == -1);
    }
}

void regression() {
    // 辺数だけでは検出できない自己ループ、多重辺、始点から届かない閉路。
    for (auto [u, v] : {std::pair{0, 0}, std::pair{0, 1}, std::pair{2, 3}}) {
        Tree<> invalid(4);
        invalid.add_edge(0, 1);
        invalid.add_edge(2, 3);
        invalid.add_edge(u, v);
        for (bool distances : {false, true}) {
            try {
                CentroidDecomposition cd(invalid, distances);
                check(false);
            } catch (const std::invalid_argument&) {}
        }
    }
    std::mt19937 rng(71419);
    for (int i = 0; i < 600; ++i) {
        int n = i % 41;
        Tree<long long> tree(n);
        std::vector<int> label(n);
        std::iota(label.begin(), label.end(), 0);
        std::shuffle(label.begin(), label.end(), rng);
        for (int v = 1; v < n; ++v) {
            int p = i % 3 == 0 ? 0 : i % 3 == 1 ? v - 1 : int(rng() % v);
            tree.add_edge(label[v], label[p], (int(rng() % 9) - 4) * 1000000000LL);
        }
        for (int v = 0; v < n; ++v) std::shuffle(tree[v].begin(), tree[v].end(), rng);
        compare(tree);
    }
}

template<class W>
void benchmark(const std::string& shape, bool weighted) {
    constexpr int n = 100000, q = 300000;
    std::mt19937 rng(71419), weights(9127);
    Tree<W> tree(n);
    for (int v = 1; v < n; ++v) {
        int p = shape == "star" ? 0 : shape == "path" ? v - 1 : int(rng() % v);
        tree.add_edge(p, v, weighted ? W(1 + weights() % 1000000) : W(1));
    }
    std::vector<int> queries(q);
    for (int& v : queries) v = int(rng() % n);
    using Clock = std::chrono::steady_clock;
    using Ms = std::chrono::duration<double, std::milli>;
    for (bool distances : {false, true}) {
        auto t0 = Clock::now();
        CentroidDecomposition cd(tree, distances);
        auto t1 = Clock::now();
        std::uint64_t sum = 0;
        if (distances) {
            for (int v : queries)
                cd.for_each_ancestor(v, [&](int c, W d, int child) {
                    sum += std::uint64_t(d) + 3 * c + child;
                });
        }
        auto t2 = Clock::now();
        int height = 0;
        for (int v : cd.order()) {
            height = std::max(height, cd.depth(v));
            sum = 31 * sum + v;
        }
        std::cout << shape << (weighted ? " weighted" : " unit")
                  << " distances=" << distances << " build_ms=" << Ms(t1 - t0).count();
        if (distances) std::cout << " ancestor_ms=" << Ms(t2 - t1).count();
        std::cout << " height=" << height << " checksum=" << sum << '\n';
    }
}
} // namespace

int main(int argc, char** argv) {
    if (argc == 1) {
        regression();
    } else if (argc == 2 && std::string(argv[1]) == "--bench") {
        for (const char* shape : {"star", "path", "random"}) {
            benchmark<int>(shape, false);
            benchmark<long long>(shape, true);
        }
    } else {
        return 1;
    }
}
