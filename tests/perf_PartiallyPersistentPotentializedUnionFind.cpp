#include "../DataStructure/PartiallyPersistentPotentializedUnionFind.hpp"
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
using UF = PartiallyPersistentPotentializedUnionFind<PotentialAdditiveGroup<>>;
using Edge = std::pair<int, int>;

void check(bool ok) {
    if (!ok) throw std::runtime_error("persistent potentialized union-find mismatch");
}

long long delta(int u, int v) { return 1000000007LL * (u - v); }

// 同じ大きさの成分を順に結合し、何度か成長した根も別の根の子にする。
std::vector<Edge> balanced(int n) {
    std::vector<Edge> edges;
    for (int width = 1; width < n; width *= 2)
        for (int i = 0; i + width < n; i += 2 * width)
            edges.emplace_back(i + width, i);
    return edges;
}

// 各時刻の代表元を全頂点分コピーし、成分の大きさは毎回数え直す。
void compare(int n, const std::vector<Edge>& edges) {
    UF uf(n);
    std::vector<int> label(n);
    std::iota(label.begin(), label.end(), 0);
    std::vector<std::vector<int>> history{label};
    for (auto [u, v] : edges) {
        int a = label[u], b = label[v];
        check(uf.merge(u, v, delta(u, v)) == (a != b));
        if (a != b) {
            if (std::count(label.begin(), label.end(), a) > std::count(label.begin(), label.end(), b))
                std::swap(a, b);
            std::replace(label.begin(), label.end(), a, b);
        }
        history.push_back(label);
        check(!uf.add_constraint(v, u, delta(v, u) + 1));
        history.push_back(label);
        check(uf.try_merge(u, v, delta(u, v)) == UF::MergeResult::already_satisfied);
        history.push_back(label);
        check(uf.time() + 1 == history.size());
        for (int x = 0; x < n; ++x) {
            check(uf.root(x) == label[x] && uf.size(x) == std::count(label.begin(), label.end(), label[x]));
            check(uf.find(x) == std::make_pair(label[x], delta(x, label[x])));
            check(uf.weight(x) == delta(x, label[x]));
            bool same = label[x] == label[u];
            check(uf.same(x, u) == same && uf.try_diff(x, u).has_value() == same);
            check(uf.consistent(x, u, delta(x, u) + 1) == !same);
            if (same) check(uf.diff(x, u) == delta(x, u));
        }
    }
    for (std::size_t t = 0; t < history.size(); ++t) {
        const auto& h = history[t];
        int count = 0;
        for (int v = 0; v < n; ++v) {
            count += h[v] == v;
            check(uf.size(v, t) == std::count(h.begin(), h.end(), h[v]));
            check(uf.find(v, t) == std::make_pair(h[v], delta(v, h[v])));
        }
        check(uf.component_count(t) == count);
    }
    try {
        uf.reset(-1);
        check(false);
    } catch (const std::length_error&) {}
    check(uf.time() + 1 == history.size());
    uf.reset(n);
    check(uf.time() == 0 && uf.component_count() == n);
    for (int i = 0; i < n; ++i) check(uf.size(i, 0) == 1 && uf.root(i) == i);
}

void regression() {
    compare(0, {});
    compare(1, {{0, 0}});
    compare(6, {{1, 1}, {0, 1}, {2, 3}, {3, 4}, {1, 4}, {5, 2}});
    compare(64, balanced(64));
    std::mt19937 rng(97231);
    for (int n = 2; n <= 40; ++n) {
        std::vector<Edge> edges;
        for (int i = 0; i < 3 * n; ++i) edges.push_back({int(rng() % n), int(rng() % n)});
        compare(n, edges);
    }
}

// --check と --bench で同じ入力を使う。乱数生成と入出力は計測区間の外。
void run(const std::string& shape, bool timed) {
    constexpr int n = 1 << 17;
    std::mt19937 rng(97231);
    std::vector<Edge> edges;
    if (shape == "balanced") {
        edges = balanced(n);
    } else if (shape == "star") {
        for (int i = 1; i < n; ++i) edges.emplace_back(i, 0);
    } else {
        for (int i = 0; i < 2 * n; ++i) edges.push_back({int(rng() % n), int(rng() % n)});
    }
    struct Query { int u, v; std::size_t t; };
    std::vector<Query> queries;
    for (int i = 0; i < 2 * n; ++i)
        queries.push_back({int(rng() % n), int(rng() % n), rng() % (edges.size() + 1)});

    using Clock = std::chrono::steady_clock;
    auto now = [timed] { return timed ? Clock::now() : Clock::time_point{}; };
    std::uint64_t sum = 0;
    auto start = now();
    UF uf(n);
    for (auto [u, v] : edges) sum += uf.add_constraint(u, v, delta(u, v));
    auto built = now();
    for (auto [u, v, t] : queries) {
        sum = 31 * sum + uf.try_diff(u, v).value_or(-1);
        sum += uf.size(u);
    }
    auto latest = now();
    for (auto [u, v, t] : queries) {
        sum = 31 * sum + uf.try_diff(u, v, t).value_or(-1);
        sum += uf.size(u, t);
    }
    auto end = now();
    std::cout << shape << " checksum=" << sum;
    if (timed) {
        using Ms = std::chrono::duration<double, std::milli>;
        std::cout << " build_ms=" << Ms(built - start).count()
                  << " latest_ms=" << Ms(latest - built).count()
                  << " history_ms=" << Ms(end - latest).count();
    }
    std::cout << '\n';
}
} // namespace

int main(int argc, char** argv) {
    if (argc == 1) {
        regression();
        return 0;
    }
    if (argc != 2) return 1;
    std::string mode = argv[1];
    if (mode != "--check" && mode != "--bench") return 1;
    for (const char* shape : {"random", "balanced", "star"}) run(shape, mode == "--bench");
}
