// Run with .github/scripts/benchmark_doubling_suite.py. Each workload uses its
// own process. Linux VmHWM includes the input but no previous workloads.
#include "Algorithm/Doubling.hpp"
#include "Algorithm/BidirectionalDoubling.hpp"
#include "Algorithm/SparseDoubling.hpp"
#include "Algorithm/LazyDoubling.hpp"
#include "Graph/FunctionalGraphMonoid.hpp"
#include "Graph/FunctionalGraphGroup.hpp"
#include "Graph/TreeDoubling.hpp"
#ifndef DOUBLING_BASELINE
#include "Algorithm/DynamicDoubling.hpp"
#endif
#include <ctime>
#include <iostream>
#include <numeric>
#include <random>
#include <string>
#ifdef __linux__
#include <fstream>
#endif

using K = std::uint64_t;
K add(K a, K b) { return a + b; } // Addition modulo 2^64.
K zero() { return 0; }
K neg(K a) { return -a; }
// POSIX process CPU time reduces interference from other concurrent builds.
constexpr int n = 100000, q = 200000;
struct Query { int v, u; K k; };
std::vector<Query> queries;
K checksum = 0;

void record(K k) { checksum = checksum * 1000003 + k; }
template<class Make, class Run>
void measure(Make make, Run run) {
    auto start = std::clock();
    auto table = make();
    auto built = std::clock();
    run(table);
    auto done = std::clock();
    auto ms = [](auto elapsed) { return 1000.0 * elapsed / CLOCKS_PER_SEC; };
    long kib = 0;
#ifdef __linux__
    std::ifstream status("/proc/self/status");
    std::string key;
    while (status >> key) {
        if (key == "VmHWM:") { status >> kib; break; }
        std::getline(status, key);
    }
#endif
    std::cout << ms(built - start) << ' ' << ms(done - built) << ' ' << kib << ' ' << checksum << '\n';
}

int main(int argc, char** argv) {
    if (argc != 2) return 1;
    std::string name = argv[1];
    std::mt19937_64 rng(271828);
    std::vector<int> p(n);
    std::vector<K> a(n);
    for (int i = 0; i < n; ++i) { p[i] = int(rng() % n); a[i] = rng() % 256; }
    queries.reserve(q);
    for (int i = 0; i < q; ++i)
        queries.push_back({int(rng() % n), int(rng() % n), rng()});
    auto jumps = [](auto& d) {
        for (const auto& x : queries) {
            auto result = d.jump(x.v, x.k % (n + 1));
            record(result.first);
            record(result.second);
        }
    };
    auto moves = [](auto& d) {
        for (const auto& x : queries) record(d.to(x.v, x.k));
    };
    if (name == "dense" || name == "batch") {
        auto make = [&] { return Doubling<K, add, zero>(p, a, n); };
        if (name == "dense") measure(make, jumps);
        else measure(make, [](auto& d) {
            for (int i = 0; i < 24; ++i)
                for (K x : d.prod_all(queries[i].k % (n + 1))) record(x);
        });
    } else if (name == "graph" || name == "chain") {
        if (name == "chain") {
            std::iota(p.begin(), p.end(), 1);
            p.back() = n - 1;
        }
        measure([&] { return FunctionalGraph(p); }, [](auto& d) {
            for (const auto& x : queries) record(d.jump(x.v, x.k % (n / 2)));
        });
    } else if (name == "monoid") {
        measure([&] { return FunctionalGraphMonoid<K, add, zero>(p, a); }, jumps);
    } else if (name == "group") {
        measure([&] { return FunctionalGraphGroup<K, add, zero, neg>(p, a); }, jumps);
    } else if (name == "permutation") {
        std::iota(p.begin(), p.end(), 0);
        std::shuffle(p.begin(), p.end(), rng);
        measure([&] { return BidirectionalDoubling<>(p, UINT64_MAX); }, [](auto& d) {
            for (const auto& x : queries) record(d.to_backward(x.v, x.k));
        });
    } else if (name == "tree") {
        Tree<> tree(n);
        for (int i = 1; i < n; ++i) tree.add_edge(int(rng() % i), i);
        tree.build();
        measure([&] { return TreeDoubling<K, add, zero>(tree, a); }, [](auto& d) {
            for (const auto& x : queries) record(d.path_prod(x.v, x.u));
        });
    } else if (name == "sparse" || name == "lazy") {
        // A small active domain, many repeated visits, full-width step counts.
        for (auto& x : queries) x.v %= 4096;
        auto f = [](int v) { return (5 * v + 1) % 4096; };
        if (name == "sparse") measure([&] { return SparseDoubling<int>(f); }, moves);
        else measure([&] { return LazyDoubling<>(1000000000, f); }, moves);
#ifndef DOUBLING_BASELINE
    } else if (name == "dynamic" || name == "updates") {
        if (name == "dynamic") {
            measure([&] { return DynamicDoubling<K, add, zero>(p, a); }, jumps);
        } else {
            measure([&] { return DynamicDoubling<K, add, zero>(p, a); }, [](auto& d) {
                for (int i = 0; i < q; ++i) {
                    const auto& x = queries[i];
                    if (i % 4 == 0) d.set_next(x.v, x.u);
                    else if (i % 4 == 1) d.set_value(x.v, x.k);
                    else {
                        auto result = d.jump(x.v, x.k);
                        record(result.first);
                        record(result.second);
                    }
                }
            });
        }
#endif
    } else return 1;
}
