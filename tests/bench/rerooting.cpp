// g++ -std=c++17 -O3 -DNDEBUG -I. tests/bench/rerooting.cpp -o reroot-bench
// ./reroot-bench [N=100000] [repeats=5] [all|path|star|balanced|random|shuffled] [all|sum|xor|max|min|mod|dist|matrix]
// -DREROOTING_BASELINE で型名・ガードを LegacyRerootingDP 用に置換した Legacy.hpp と比較する。
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <functional>
#include <iomanip>
#include <iostream>
#include <random>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "Graph/Graph.hpp"
#include "DataStructure/RerootingDP.hpp"
#ifdef REROOTING_BASELINE
#include "Legacy.hpp"
#endif

using TreeGraph = Graph<int>;
using Edge = TreeGraph::Edge;
using Clock = std::chrono::steady_clock;
using Hash = std::uint64_t;
using Int = long long;
constexpr Int mod = 998244353;
struct Mint { Int value; };
struct Dist { Int sum, size; };
struct Matrix { Int a, b, c, d; };

Hash digest(Int x) { return Hash(x); }
Hash digest(Mint x) { return x.value; }
Hash digest(Dist x) { return Hash(x.sum) * 1000000007 + x.size; }
Hash digest(Matrix x) { return ((Hash(x.a) * mod + x.b) * mod + x.c) * mod + x.d; }

TreeGraph make_tree(int n, const std::string& shape) {
    TreeGraph g(n);
    std::mt19937 rng(1102);
    std::vector<int> labels(n);
    for (int v = 0; v < n; ++v) labels[v] = v;
    if (shape == "shuffled") {
        std::mt19937 shuffle_rng(743);
        std::shuffle(labels.begin(), labels.end(), shuffle_rng);
    }
    for (int v = 1; v < n; ++v) {
        int p = v - 1;
        if (shape == "star") p = 0;
        if (shape == "balanced") p = (v - 1) / 2;
        if (shape == "random" || shape == "shuffled") p = int(rng() % v);
        g.add_edge(labels[p], labels[v], 1 + int(rng() % 100));
    }
    if (shape == "random" || shape == "shuffled") {
        // 親辺が先頭とは限らない順序でも非可換演算を検査する。
        for (int v = 0; v < n; ++v) {
            for (int i = int(g[v].size()); i > 1; --i) {
                std::swap(g[v][i - 1], g[v][rng() % i]);
            }
        }
    }
    return g;
}

struct Sample {
    double ms;
    Hash hash;
};

template <class Build>
Sample measure(Build build) {
    const auto begin = Clock::now();
    auto dp = build();
    const auto end = Clock::now();
    Hash h = 1;
    for (const auto& x : dp.ans) h = h * 1000000007 + digest(x);
    for (const auto& x : dp.bottom_up_dp) h = h * 1000000007 + digest(x);
    return {std::chrono::duration<double, std::milli>(end - begin).count(), h};
}

struct Variant {
    const char* name;
    std::function<Sample()> run;
    std::vector<double> times{};
};

// 各方式を 1 回ずつウォームアップした後、測定の順番を毎回ずらす。
void compare(const std::string& shape, int n, int repeats, const std::string& op,
             std::vector<Variant>& cases) {
    Hash expected = 0;
    const int count = int(cases.size());
    for (int t = 0; t <= repeats; ++t) {
        for (int i = 0; i < count; ++i) {
            auto& test = cases[(t + i) % count];
            const auto sample = test.run();
            if (t == 0 && i == 0) expected = sample.hash;
            if (sample.hash != expected) {
                throw std::runtime_error("checksum mismatch: " + shape + "/" + op + "/" + test.name);
            }
            if (t > 0) test.times.push_back(sample.ms);
        }
    }
    for (auto& test : cases) {
        auto& a = test.times;
        std::sort(a.begin(), a.end());
        const double median = (a[(repeats - 1) / 2] + a[repeats / 2]) * 0.5;
        std::cout << shape << ',' << n << ',' << repeats << ',' << op << ',' << test.name
                  << ',' << median << ',' << expected << '\n';
    }
}

template <class T, class Merge, class AddEdge, class AddVertex, class... Extra>
void benchmark(TreeGraph& g, const std::string& shape, int repeats, const std::string& op,
               T id, Merge merge, AddEdge edge, AddVertex vertex, Extra... extra) {
    std::vector<Variant> cases;
#ifdef REROOTING_BASELINE
    cases.push_back({"legacy", [&] {
        return measure([&] { return LegacyRerootingDP(g, merge, edge, vertex, id); });
    }});
#endif
    auto add = [&](const char* name, auto policy) {
        cases.push_back({name, [&, policy] {
            return measure([&] { return RerootingDP(g, policy, edge, vertex, id); });
        }});
    };
    add("generic", merge);
    (add(extra.first, extra.second), ...);
    compare(shape, g.size(), repeats, op, cases);
}

int main(int argc, char** argv) {
    const int n = argc > 1 ? std::stoi(argv[1]) : 100000;
    const int repeats = argc > 2 ? std::stoi(argv[2]) : 5;
    const std::string shape_filter = argc > 3 ? argv[3] : "all";
    const std::string op_filter = argc > 4 ? argv[4] : "all";
    if (n < 1 || repeats < 1 || argc > 5) return 1;

    std::cout << "shape,n,repeats,op,variant,median_ms,checksum\n" << std::fixed << std::setprecision(4);
    bool ran = false;
    for (const std::string shape : {"path", "star", "balanced", "random", "shuffled"}) {
        if (shape_filter != "all" && shape_filter != shape) continue;
        auto g = make_tree(n, shape);
        auto run = [&](const char* name, auto... args) {
            if (op_filter != "all" && op_filter != name) return;
            benchmark(g, shape, repeats, name, args...);
            ran = true;
        };

        auto step = [](Int x, const Edge& e) { return x + e.cost; };
        auto add = [](Int x, int v) { return x + v % 97 + 1; };
        run("sum", 0LL, std::plus<Int>{}, step, add, std::pair{"sum", rerooting_sum<Int>()});
        run("xor", 0LL, std::bit_xor<Int>{}, step, add, std::pair{"xor", rerooting_xor<Int>()});
        run("max", 0LL, [](Int a, Int b) { return std::max(a, b); }, step, add,
            std::pair{"max", rerooting_max<Int>()});
        run("min", 1LL << 60, [](Int a, Int b) { return std::min(a, b); }, step,
            [](Int x, int v) { return std::min(x, Int(v % 997)); },
            std::pair{"min", rerooting_min<Int>()});

        // 頂点を含む連結部分木の個数。
        auto product = [](Mint x, Mint y) { return Mint{x.value * y.value % mod}; };
        run("mod", Mint{1}, product,
            [](Mint x, const Edge&) { return Mint{(x.value + 1) % mod}; },
            [](Mint x, int) { return x; }, std::pair{"commutative", rerooting_commutative(product)});

        // 重み付き距離和と頂点数。
        auto plus = [](Dist x, Dist y) { return Dist{x.sum + y.sum, x.size + y.size}; };
        auto neg = [](Dist x) { return Dist{-x.sum, -x.size}; };
        run("dist", Dist{0, 0}, plus,
            [](Dist x, const Edge& e) { return Dist{x.sum + x.size * e.cost, x.size}; },
            [](Dist x, int) { return Dist{x.sum, x.size + 1}; },
            std::pair{"group", rerooting_group(plus, neg)},
            std::pair{"commutative", rerooting_commutative(plus)});

        // 非可換な 2×2 行列積。
        run("matrix", Matrix{1, 0, 0, 1},
            [](Matrix x, Matrix y) {
                return Matrix{(x.a * y.a + x.b * y.c) % mod, (x.a * y.b + x.b * y.d) % mod,
                              (x.c * y.a + x.d * y.c) % mod, (x.c * y.b + x.d * y.d) % mod};
            },
            [](Matrix x, const Edge& e) {
                return Matrix{(x.a + x.b * e.cost) % mod, x.b, (x.c + x.d * e.cost) % mod, x.d};
            },
            [](Matrix x, int v) {
                return Matrix{x.a, (x.b + x.a * (v + 1)) % mod, x.c, (x.d + x.c * (v + 1)) % mod};
            });
    }
    return ran ? 0 : 1;
}
