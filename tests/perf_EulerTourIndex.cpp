// g++ -std=c++17 -O3 -DNDEBUG tests/perf_EulerTourIndex.cpp -o tour
// 引数なしで愚直解と比較。--check で大きな入力の照合値、--bench で所要時間も出す。
#include "../Graph/EulerTourIndex.hpp"
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <iostream>
#include <limits>
#include <numeric>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
void check(bool ok) {
    if (!ok) throw std::logic_error("EulerTourIndex mismatch");
}

void regression() {
    std::mt19937 rng(19571);
    for (int trial = 0; trial < 240; ++trial) {
        int n = 1 + trial % 31;
        std::vector<int> label(n);
        std::iota(label.begin(), label.end(), 0);
        std::shuffle(label.begin(), label.end(), rng);
        Tree<> tree(n, label[0]);
        // 親を決めた時点で根からの経路を記録し、分解順によらず照合する。
        std::vector<std::vector<int>> paths(n);
        paths[label[0]] = {label[0]};
        for (int i = 1; i < n; ++i) {
            int j = trial % 5 == 0 ? 0 : trial % 5 == 1 ? i - 1 :
                    trial % 5 == 2 ? (i - 1) / 2 : int(rng() % i);
            int p = label[j], v = label[i];
            paths[v] = paths[p];
            paths[v].push_back(v);
            if (trial % 2) tree.add_directed_edge(p, v);
            else tree.add_edge(p, v);
        }
        for (int v = 0; v < n; ++v) std::shuffle(tree[v].begin(), tree[v].end(), rng);
        if (trial % 4 < 2) tree.build();
        EulerTourIndex t(tree);
        for (int u = 0; u < n; ++u) {
            const auto& a = paths[u];
            check(t.chain_vertex_at(t.chain_pos(u)) == u);
            for (int k = 0; k < int(a.size()); ++k)
                check(t.kth_ancestor(u, k) == a[a.size() - 1 - k]);
            check(t.kth_ancestor(u, -1) == -1 && t.kth_ancestor(u, int(a.size())) == -1);
            for (int v = 0; v < n; ++v) {
                const auto& b = paths[v];
                int d = 0;
                while (d + 1 < int(std::min(a.size(), b.size())) && a[d + 1] == b[d + 1]) ++d;
                check(t.lca(u, v) == a[d]);
                std::vector<int> path(a.begin() + d, a.end());
                std::reverse(path.begin(), path.end());
                path.insert(path.end(), b.begin() + d + 1, b.end());
                for (int k = 0; k < int(path.size()); ++k) check(t.jump(u, v, k) == path[k]);
                for (int k : {std::numeric_limits<int>::min(), -1, int(path.size()),
                              std::numeric_limits<int>::max()})
                    check(t.jump(u, v, k) == -1);
                for (bool edges : {false, true}) {
                    std::vector<int> got;
                    t.for_each_path(u, v, edges, [&](int l, int r, bool rev) {
                        check(0 <= l && l < r && r <= n);
                        for (int i = 0; i < r - l; ++i)
                            got.push_back(t.chain_vertex_at(rev ? r - 1 - i : l + i));
                    });
                    if (edges) path.erase(std::find(path.begin(), path.end(), a[d]));
                    check(got == path);
                    int calls = 0;
                    int first = t.find_first_on_path(u, v, edges, [&](int l, int r, bool rev) {
                        ++calls;
                        return rev ? r - 1 : l;
                    });
                    check(calls == int(!path.empty()));
                    check(first == (path.empty() ? -1 : edges ? t.vertex_to_edge(path[0]) : path[0]));
                }
            }
        }
    }
}

void workload(const std::string& shape, bool timed) {
    constexpr int n = 200000, q = 300000;
    std::mt19937 rng(71389);
    std::vector<int> label(n);
    std::iota(label.begin(), label.end(), 0);
    if (shape == "shuffled") std::shuffle(label.begin(), label.end(), rng);
    Tree<> tree(n, label[0]);
    for (int i = 1; i < n; ++i) {
        int p = shape == "star" ? 0 : shape == "path" ? i - 1 :
                shape == "binary" ? (i - 1) / 2 : int(rng() % i);
        tree.add_edge(label[p], label[i]);
    }
    EulerTourIndex t(tree);
    struct Query { int u, v, k; };
    std::vector<Query> queries(q);
    for (auto& [u, v, k] : queries) {
        u = int(rng() % n);
        v = int(rng() % n);
        int len = t.depth(u) + t.depth(v) - 2 * t.depth(t.lca(u, v));
        k = int(rng() % (len + 1));
    }
    auto run = [&](const char* name, auto query) {
        using Clock = std::chrono::steady_clock;
        std::uint64_t sum = 0;
        auto start = timed ? Clock::now() : Clock::time_point{};
        for (auto x : queries) sum = sum * 31 + query(x);
        auto end = timed ? Clock::now() : Clock::time_point{};
        std::cout << shape << ' ' << name << " checksum=" << sum;
        if (timed) std::cout << " ms=" << std::chrono::duration<double, std::milli>(end - start).count();
        std::cout << '\n';
    };
    run("lca", [&](Query x) { return t.lca(x.u, x.v); });
    run("jump", [&](Query x) { return t.jump(x.u, x.v, x.k); });
    run("path", [&](Query x) {
        std::uint64_t value = 0;
        t.for_each_path(x.u, x.v, bool(x.u & 1), [&](int l, int r, bool rev) {
            value = value * 31 + ((std::uint64_t(l) * n + r) * 2 + rev);
        });
        return value;
    });
    run("first", [&](Query x) {
        return t.find_first_on_path(x.u, x.v, false,
            [](int l, int r, bool rev) { return rev ? r - 1 : l; });
    });
}
} // namespace

int main(int argc, char** argv) {
    if (argc == 1) {
        regression();
    } else if (argc == 2 && (std::string(argv[1]) == "--bench" || std::string(argv[1]) == "--check")) {
        for (const char* shape : {"random", "shuffled", "binary", "star", "path"})
            workload(shape, std::string(argv[1]) == "--bench");
    } else {
        return 1;
    }
}
