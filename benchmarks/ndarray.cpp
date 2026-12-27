// g++ -std=c++17 -O3 -DNDEBUG -march=native benchmarks/ndarray.cpp -o /tmp/ndarray
#include "../DataStructure/NDArray.hpp"

#include <chrono>
#include <cstdlib>
#include <iostream>
#include <random>

namespace {

using Clock = std::chrono::steady_clock;
using State = std::array<int, 3>;
using Row = std::vector<unsigned>;
using Plane = std::vector<Row>;
using Nested = std::vector<Plane>;
using Table = Array3D<unsigned>;

// 小さな状態数を持つ 3 次元 DP。生成・連続方向の遷移・ランダム読み出しを分ける。
constexpr int n = 600, m = 256, k = 8;
constexpr std::size_t count = n * m * k;
constexpr int rounds = 9;

double ms(Clock::time_point a, Clock::time_point b) {
    return std::chrono::duration<double, std::milli>(b - a).count();
}

template <class Make, class Access>
long long measure(const char* name, const std::vector<State>& queries, Make make, Access at,
                  std::size_t bytes, std::size_t allocations) {
    std::array<double, rounds> init{}, dp{}, random{};
    long long checksum = 0;
    for (int rep = -1; rep < rounds; ++rep) {
        auto t0 = Clock::now();
        auto a = make();
        auto t1 = Clock::now();
        for (int i = 1; i < n; ++i) {
            for (int j = 0; j < m; ++j) {
                for (int l = 0; l < k; ++l) {
                    at(a, i, j, l) = at(a, i - 1, j, l) * 33u + unsigned(i + j + l);
                }
            }
        }
        auto t2 = Clock::now();
        for (auto [i, j, l] : queries) checksum += at(a, i, j, l);
        auto t3 = Clock::now();
        if (rep >= 0) {
            init[rep] = ms(t0, t1);
            dp[rep] = ms(t1, t2);
            random[rep] = ms(t2, t3);
        }
    }
    auto median = [](auto values) {
        std::sort(values.begin(), values.end());
        return values[rounds / 2];
    };
    std::cout << name << " init_ms=" << median(init) << " dp_ms=" << median(dp)
              << " random_ms=" << median(random) << " logical_bytes=" << bytes
              << " live_buffers=" << allocations << " checksum=" << checksum << '\n';
    return checksum;
}

} // namespace

int main() {
    std::mt19937 rng(1001);
    std::vector<State> queries(1000000);
    for (auto& p : queries) p = {int(rng() % n), int(rng() % m), int(rng() % k)};
    // 要素と vector オブジェクトの合計。余剰 capacity、アロケータの管理領域は除外。
    constexpr std::size_t payload = count * sizeof(unsigned);
    auto nested = measure("nested", queries, [] { return Nested(n, Plane(m, Row(k, 1))); },
        [](Nested& a, int i, int j, int l) -> unsigned& { return a[i][j][l]; },
        sizeof(Nested) + n * sizeof(Plane) + n * m * sizeof(Row) + payload, 1 + n + n * m);
    auto flat = measure("flat", queries, [] { return Row(count, 1); },
        [](Row& a, int i, int j, int l) -> unsigned& { return a[(i * m + j) * k + l]; },
        sizeof(Row) + payload, 1);
    auto nd = measure("Array3D", queries, [] { return Table(n, m, k, 1); },
        [](Table& a, int i, int j, int l) -> unsigned& { return a(i, j, l); },
        sizeof(Table) + payload, 1);
    if (nested != nd || flat != nd) std::abort();
}
