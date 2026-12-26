// g++ -std=c++17 -O3 -DNDEBUG tests/perf_PartiallyPersistentUnionFind.cpp -o ppuf
// ./ppuf          全時刻・全頂点の成分サイズを愚直解と比較
// ./ppuf --bench  同じ入力で操作ごとに時間とチェックサムを出力
#include "../DataStructure/PartiallyPersistentUnionFind.hpp"
#include <algorithm>
#include <chrono>
#include <cstddef>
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
    if (!ok) throw std::logic_error("PartiallyPersistentUnionFind mismatch");
}

void regression() {
    std::mt19937 rng(73681);
    PartiallyPersistentUnionFind uf;
    // 成長の前後に重複併合を挟み、履歴長が 2 のべき乗の近傍でも全時刻を調べる。
    for (int n : {1, 2, 3, 4, 5, 6, 32, 33, 34, 1024, 1025, 1026}) {
        uf.reset(n);
        for (int v = 1; v < n; ++v) {
            uf.merge(0, 0);
            uf.merge(0, v);
        }
        uf.merge(0, 0);
        for (std::size_t t = 0; t <= uf.time(); ++t)
            check(uf.size(0, t) == 1 + int(t / 2));
    }

    for (int trial = 0; trial < 100; ++trial) {
        int n = 1 + trial % 16;
        uf.reset(n);
        std::vector<std::vector<int>> history(1, std::vector<int>(n));
        std::iota(history[0].begin(), history[0].end(), 0);
        for (int i = 0; i < 3 * n; ++i) {
            int u = rng() % n, v = rng() % n;
            if (i % 5 == 1) v = u;
            history.push_back(history.back());
            auto& id = history.back();
            int a = id[u], b = id[v];
            if (std::count(id.begin(), id.end(), a) < std::count(id.begin(), id.end(), b))
                std::swap(a, b);
            std::replace(id.begin(), id.end(), b, a);
            check(uf.merge(u, v) == a && uf.time() == history.size() - 1);
        }
        for (std::size_t t = 0; t < history.size(); ++t) {
            const auto& id = history[t];
            for (int v = 0; v < n; ++v) {
                check(uf.root(v, t) == id[v]);
                check(uf.size(v, t) == std::count(id.begin(), id.end(), id[v]));
            }
        }
    }
}

struct Query {
    int u, v;
    std::size_t t;
};

template<class F>
void measure(const std::string& shape, const char* op, const std::vector<Query>& queries, F f) {
    std::uint64_t sum = 0;
    auto start = std::chrono::steady_clock::now();
    for (auto q : queries) sum = 31 * sum + f(q);
    auto elapsed = std::chrono::steady_clock::now() - start;
    std::cout << shape << ' ' << op << ' '
              << std::chrono::duration<double, std::milli>(elapsed).count()
              << " ms checksum=" << sum << '\n';
}

void benchmark(const std::string& shape) {
    constexpr int n = 1 << 17;
    std::mt19937 rng(73681);
    PartiallyPersistentUnionFind uf(n);
    if (shape == "balanced") {
        for (int w = 1; w < n; w *= 2)
            for (int i = 0; i < n; i += 2 * w) uf.merge(i, i + w);
    } else if (shape == "sparse") {
        for (int i = 0; i < n / 2; ++i) {
            int u = rng() % n, v = rng() % n;
            uf.merge(u, v);
        }
    } else {
        std::vector<std::pair<int, int>> edges;
        for (int i = 1; i < n; ++i) edges.emplace_back(i, rng() % i);
        for (int i = 0; i < n; ++i) {
            int u = rng() % n, v = rng() % n;
            edges.emplace_back(u, v);
        }
        std::shuffle(edges.begin(), edges.end(), rng);
        for (auto [u, v] : edges) uf.merge(u, v);
    }
    std::vector<Query> queries(500000);
    for (auto& q : queries)
        q = {int(rng() % n), int(rng() % n), rng() % (uf.time() + 1)};
    measure(shape, "size", queries, [&](Query q) { return uf.size(q.u, q.t); });
    if (shape == "sparse") return;
    // AGC002 D と同様に、2 成分の頂点数の和が初めて閾値以上になる時刻を探す。
    queries.resize(20000);
    measure(shape, "threshold", queries, [&](Query q) {
        int z = 3 + int(q.t % (n - 2));
        std::size_t lo = 0, hi = uf.time();
        while (hi - lo > 1) {
            auto t = (lo + hi) / 2;
            int a = uf.root(q.u, t), b = uf.root(q.v, t);
            int count = uf.size(a, t) + (a == b ? 0 : uf.size(b, t));
            if (count >= z) hi = t;
            else lo = t;
        }
        return hi;
    });
}
} // namespace

int main(int argc, char** argv) {
    if (argc == 1) {
        regression();
    } else if (argc == 2 && std::string(argv[1]) == "--bench") {
        for (const char* shape : {"random", "sparse", "balanced"}) benchmark(shape);
    } else {
        return 1;
    }
}
