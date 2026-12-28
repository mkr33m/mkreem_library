// g++ -std=c++17 -I"$ACL_INCLUDE_DIR" -O3 -DNDEBUG benchmarks/max_flow.cpp -o bench
// ./bench [rounds] [all|sparse|dense|layered|grid|bipartite|skewed|chains|paths] [0|32|64] [reserve] [seed]
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <random>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>
#include <atcoder/maxflow.hpp>
#include "../Graph/MaxFlow.hpp"

struct Arc {
    int u, v, c;
};

struct Instance {
    const char *name;
    int s, t;
    std::vector<Arc> arcs;
    bool unit;
    Instance(const char *name, int n, bool unit = false)
        : name(name), s(n), t(n + 1), unit(unit) {}
    void add(int u, int v, int c) { arcs.push_back({u, v, c}); }
};

std::vector<Instance> inputs(unsigned seed) {
    std::mt19937 rng(seed);
    auto rand_below = [&](int n) { return int(rng() % n); };
    std::vector<Instance> res;
    {
        constexpr int n = 16000;
        Instance g("sparse", n);
        for (int i = 0; i < n / 16; ++i) {
            g.add(g.s, i, 2000);
            g.add(n - 1 - i, g.t, 2000);
        }
        for (int i = 0; i < 6 * n; ++i) {
            int u = rand_below(n);
            int v = rand_below(n);
            g.add(u, v, 1 + rand_below(1000));
        }
        res.push_back(std::move(g));
    }
    {
        constexpr int n = 320;
        Instance g("dense", n);
        for (int i = 0; i < n; ++i) {
            g.add(g.s, i, 1 + rand_below(30000));
            g.add(i, g.t, 1 + rand_below(30000));
            for (int j = 0; j < n; ++j)
                if (i != j) g.add(i, j, 1 + rand_below(1000));
        }
        res.push_back(std::move(g));
    }
    {
        constexpr int w = 400, h = 32;
        Instance g("layered", w * h);
        for (int i = 0; i < w; ++i) {
            g.add(g.s, i, 2400);
            g.add((h - 1) * w + i, g.t, 2400);
        }
        for (int i = 0; i + 1 < h; ++i)
            for (int j = 0; j < w; ++j)
                for (int k = 0; k < 5; ++k) {
                    int v = (i + 1) * w + rand_below(w);
                    g.add(i * w + j, v, 1 + rand_below(1000));
                }
        res.push_back(std::move(g));
    }
    {
        constexpr int w = 120;
        Instance g("grid", w * w);
        auto link = [&](int u, int v) {
            int c = 1 + rand_below(10);
            g.add(u, v, c);
            g.add(v, u, c);
        };
        for (int i = 0; i < w * w; ++i) {
            if (i % w) link(i - 1, i);
            if (i >= w) link(i - w, i);
            int k = rand_below(3);
            if (k == 0) g.add(g.s, i, 1 + rand_below(60));
            if (k == 1) g.add(i, g.t, 1 + rand_below(60));
        }
        res.push_back(std::move(g));
    }
    {
        constexpr int n = 10000;
        Instance g("bipartite", n * 2, true);
        for (int i = 0; i < n; ++i) {
            g.add(g.s, i, 1);
            g.add(i + n, g.t, 1);
        }
        for (int i = 0; i < 7 * n; ++i) {
            int u = rand_below(n);
            g.add(u, n + rand_below(n), 1);
        }
        res.push_back(std::move(g));
    }
    {
        // 左の 3/4 は右の半分しか使えない。孤立点はなく、最大マッチングは 3n/4。
        constexpr int n = 12000;
        Instance g("skewed", n * 2, true);
        for (int i = 0; i < n; ++i) {
            g.add(g.s, i, 1);
            g.add(i + n, g.t, 1);
            int width = i < 3 * n / 4 ? n / 2 : n;
            for (int k = 0; k < 5; ++k)
                g.add(i, n + (k == 2 ? i % width : rand_below(width)), 1);
            if (width == n) g.add(i, n + i - n / 4, 1);
        }
        res.push_back(std::move(g));
    }
    {
        // 長さの異なる鎖。初回に左 i と右 i-1 を優先すると各鎖に長い交互路が残る。
        constexpr int h = 140, n = h * (h + 1) / 2;
        Instance g("chains", n * 2, true);
        for (int i = 0; i < n; ++i) {
            g.add(g.s, i, 1);
            g.add(i + n, g.t, 1);
        }
        for (int len = 1, end = 0; len <= h; ++len) {
            end += len;
            for (int i = end - 1; i >= end - len; --i) {
                g.add(i, n + i, 1);
                if (i > end - len) g.add(i, n + i - 1, 1);
            }
        }
        res.push_back(std::move(g));
    }
    {
        constexpr int n = 50000;
        Instance g("paths", n, true);
        for (int i = 0; i < n; ++i) {
            g.add(g.s, i, 1);
            g.add(i, g.t, 1);
        }
        res.push_back(std::move(g));
    }
    return res;
}

struct Results {
    std::vector<double> total, solve;
    static double median(std::vector<double> a) {
        std::sort(a.begin(), a.end());
        return (a[a.size() / 2] + a[(a.size() - 1) / 2]) / 2;
    }
};

template<class Cap, class Graph>
long long measure(const Instance &x, bool reserve, Results &r, bool warmup) {
    using Clock = std::chrono::steady_clock;
    using Ms = std::chrono::duration<double, std::milli>;
    const Cap scale = sizeof(Cap) == 8 && !x.unit ? 1000000007 : 1;
    auto start = Clock::now();
    Graph g(x.t + 1);
    if constexpr (std::is_same_v<Graph, MaxFlow<Cap>>)
        if (reserve) g.reserve(int(x.arcs.size()));
    for (auto e : x.arcs) g.add_edge(e.u, e.v, scale * e.c);
    auto built = Clock::now();
    Cap f = g.flow(x.s, x.t);
    auto done = Clock::now();
    if (!warmup) {
        r.total.push_back(Ms(done - start).count());
        r.solve.push_back(Ms(done - built).count());
    }
    if (f < 0 || f % scale) std::abort();
    return f / scale;
}

template<class Cap>
void bench(const Instance &x, int rounds, bool reserve, long long &expected) {
    Results acl, own;
    for (int i = -1; i < rounds; ++i) {
        for (int j = 0; j < 2; ++j) {
            const bool use_acl = (i + j) % 2 == 0;
            auto f = use_acl ? measure<Cap, atcoder::mf_graph<Cap>>(x, reserve, acl, i < 0)
                             : measure<Cap, MaxFlow<Cap>>(x, reserve, own, i < 0);
            if (expected == -1) expected = f;
            if (expected != f) {
                std::fprintf(stderr, "%s %s expected %lld got %lld\n",
                             x.name, use_acl ? "ACL" : "MaxFlow", expected, f);
                std::exit(1);
            }
        }
    }
    double a = Results::median(acl.total), b = Results::median(own.total);
    double c = Results::median(acl.solve), d = Results::median(own.solve);
    std::printf("%-10s %2d %6d %7d %8lld | %8.3f %8.3f %5.2fx | %8.3f %8.3f %5.2fx\n",
                x.name, int(sizeof(Cap) * 8), x.t + 1, int(x.arcs.size()), expected,
                a, b, a / b, c, d, c / d);
    std::fflush(stdout);
}

int main(int argc, char **argv) {
    int rounds = argc > 1 ? std::max(1, std::atoi(argv[1])) : 5;
    std::string only = argc > 2 ? argv[2] : "all";
    int bits = argc > 3 ? std::atoi(argv[3]) : 0;
    bool reserve = argc <= 4 || std::atoi(argv[4]);
    unsigned seed = argc > 5 ? std::strtoul(argv[5], nullptr, 10) : 123456;
    std::printf("medians in ms, %d rounds + warm-up, reserve=%d, seed=%u\n",
                rounds, int(reserve), seed);
    std::puts("case       bit      V       E   flow/scale | totalACL MaxFlow   gain | solveACL MaxFlow   gain");
    bool any = false;
    for (const auto &x : inputs(seed)) {
        if (only != "all" && only != x.name) continue;
        long long expected = -1;
        if (!bits || bits == 32) bench<int>(x, rounds, reserve, expected);
        if (!bits || bits == 64) bench<long long>(x, rounds, reserve, expected);
        any |= expected >= 0;
    }
    return any ? 0 : 2;
}
