// g++ -std=c++20 -O3 -DNDEBUG -I. benchmarks/sparse_fps_exp.cpp -o bench
// ./bench > /dev/null    （計測値は標準エラーに出す）
#include "Math/SparseFPSExp.hpp"
#include "tests/verify/modint/yosupo_io.hpp"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <random>
#include <vector>

using Mint = ModInt998244353;
using Clock = std::chrono::steady_clock;

int main() {
    constexpr int n = 1000000, trials = 11;
    std::mt19937 rng(9883);
    for (int d : {1, 2, 3, 4, 5, 7, 8, 9, 10, 16, 17, 32, 0}) {
        std::vector<std::pair<int, Mint>> terms;
        for (int j = 1; j <= d; ++j) terms.emplace_back(j, rng());
        if (!d) terms = {{1, 3}, {2, -5}, {3, 7}, {4, 1}, {400000, 123}, {500000, 1}};
        const auto ref = sparse_fps_exp(n, terms);
        double calc[trials], print[trials], total[trials];
        for (int r = 0; r < trials; ++r) {
            const auto t0 = Clock::now();
            const auto g = sparse_fps_exp(n, terms);
            const auto t1 = Clock::now();
            io::out.write_many(g, ' ');
            io::out.flush();
            std::fflush(stdout);
            const auto t2 = Clock::now();
            if (g != ref) return 1;
            calc[r] = std::chrono::duration<double, std::milli>(t1 - t0).count();
            print[r] = std::chrono::duration<double, std::milli>(t2 - t1).count();
            total[r] = std::chrono::duration<double, std::milli>(t2 - t0).count();
        }
        for (auto p : {calc, print, total}) std::sort(p, p + trials);
        std::fprintf(stderr, "sparse-exp d=%d k=%d calc=%.3f ms output=%.3f ms total=%.3f ms\n",
                     terms.back().first, int(terms.size()), calc[trials / 2], print[trials / 2], total[trials / 2]);
    }
}
