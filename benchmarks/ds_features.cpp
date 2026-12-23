// g++ -std=c++17 -O3 -DNDEBUG -Iac-library benchmarks/ds_features.cpp -o bench
// /usr/bin/time -v ./bench single    # 1 ケースずつ計測可能。引数なしならすべて。
#include "../DataStructure/DynamicSegtree2D.hpp"
#include "../DataStructure/LazySegtree_arith.hpp"
#include "../DataStructure/LazySegtree_arith_add.hpp"
#include "../String/SparseTrie.hpp"
#include "../String/Trie.hpp"

#include <chrono>
#include <iostream>
#include <random>
#include <string>
#include <vector>

namespace {
long long sum_op(long long a, long long b) { return a + b; }
long long zero() { return 0; }

template<class TrieType>
long long chain() {
    TrieType trie(250000);
    std::string s(240000, 'x');
    trie.insert(s);
    return trie.lcp_sum(s);
}

enum class Rows { Single, Random, Clustered };
long long rectangles(Rows mode) {
    const int n = mode == Rows::Single ? 200000 : 100000;
    const long long h = mode == Rows::Random ? 1000000001 : (1LL << 60);
    const long long w = mode == Rows::Single ? n : 1000000001;
    std::mt19937_64 rng(2026);
    DynamicSegtree2D<long long, sum_op, zero> t(h, w);
    auto sample = [&]() -> long long { return rng() % (mode == Rows::Random ? h : 10); };
    for (int i = 0; i < n; ++i) {
        const long long x = mode == Rows::Single ? 0 : sample();
        const long long y = mode == Rows::Single ? i : rng() % w;
        t.add(x, y, 1);
    }
    long long checksum = t.all_prod();
    for (int i = 0; i < n / 2; ++i) {
        const long long xr = mode == Rows::Single ? 1 : sample();
        checksum += t.prod(0, xr, 0, rng() % w);
    }
    return checksum;
}
} // namespace

int main(int argc, char** argv) {
    const std::string choice = argc > 1 ? argv[1] : "";
    auto run = [&](const char* name, auto f) {
        if (!choice.empty() && choice != name) return;
        const auto start = std::chrono::steady_clock::now();
        const long long checksum = f();
        const auto elapsed = std::chrono::steady_clock::now() - start;
        std::cout << name << ' ' << std::chrono::duration<double, std::milli>(elapsed).count()
                  << " ms, checksum " << checksum << '\n';
    };
    run("assign", [] {
        std::vector<long long> a(1 << 20, 5);
        arith::LazySegtree_arith<long long> t(a);
        return t.all_prod().sum;
    });
    run("add", [] {
        arith_add::LazySegtree_arith<long long> t(1 << 20);
        t.apply(0, 1 << 20, {1, 0});
        return t.all_prod().sum;
    });
    run("sparse", chain<SparseTrie<>>);
    run("dense", chain<Trie<256, 0>>);
    run("single", [] { return rectangles(Rows::Single); });
    run("random", [] { return rectangles(Rows::Random); });
    run("clustered", [] { return rectangles(Rows::Clustered); });
}
