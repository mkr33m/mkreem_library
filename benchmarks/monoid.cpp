// g++ -std=c++17 -O3 -DNDEBUG benchmarks/monoid.cpp -o bench
#include "../DataStructure/Segtree.hpp"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <random>
#include <vector>

using M = monoid::MaxSubarray<long long>;
using Clock = std::chrono::steady_clock;

int main() {
    const int n = 200000;
    std::mt19937 rng(34899);
    std::vector<int> a(n);
    for (int& x : a) x = int(rng() % 2001) - 1000;
    std::vector<double> times[2];
    long long answer = 0;
    for (int round = 0; round < 12; ++round) {
        for (int i = 0; i < 2; ++i) {
            const int mode = i ^ (round & 1);
            const auto start = Clock::now();
            long long best;
            if (mode) {
                MaxSubarraySegtree<long long> t(a);
                best = t.all_prod().best;
            } else {
                MonoidSegtree<M> t(monoid::make_leaves<M>(a));
                best = t.all_prod().best;
            }
            const double ms = std::chrono::duration<double, std::milli>(Clock::now() - start).count();
            if (round == 0 && i == 0) answer = best;
            if (answer != best) std::abort();
            if (round) times[mode].push_back(ms);
        }
    }
    for (auto& t : times) std::sort(t.begin(), t.end());
    std::printf("n=%d best=%lld intermediate=%.3f ms direct=%.3f ms saved=%zu bytes\n",
                n, answer, times[0][5], times[1][5], n * sizeof(M::S));
}
