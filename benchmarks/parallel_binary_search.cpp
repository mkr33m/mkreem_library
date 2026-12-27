// g++ -std=c++17 -O3 -DNDEBUG benchmarks/parallel_binary_search.cpp -o bench
#include "../Algorithm/parallel_binary_search.hpp"
#include "../DataStructure/RollbackUnionFind.hpp"
#include "../DataStructure/UnionFind.hpp"
#include <algorithm>
#include <array>
#include <chrono>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <random>
#include <stdexcept>
#include <utility>
#include <vector>

// 比較用。各ラウンドで次の判定時刻ごとにクエリを連結し、最後の時刻まで進める。
template<class Reset, class Apply, class Check>
std::vector<int> flat(int m, int q, Reset reset, Apply apply, Check check) {
    std::vector<int> lo(q, -1), hi(q, m + 1), head(m + 1, -1), next(q);
    while (true) {
        int last = -1;
        for (int i = 0; i < q; ++i) {
            if (hi[i] == lo[i] + 1) continue;
            const int mid = (lo[i] + hi[i]) / 2;
            next[i] = std::exchange(head[mid], i);
            last = std::max(last, mid);
        }
        if (last == -1) return hi;
        reset();
        for (int t = 0; t <= last; ++t) {
            if (t) apply(t - 1);
            for (int i = std::exchange(head[t], -1); i != -1; i = next[i]) {
                (check(i) ? hi[i] : lo[i]) = t;
            }
        }
    }
}

template<class Run>
void measure(const char* name, Run run) {
    using Clock = std::chrono::steady_clock;
    const auto expected = run(0);
    std::array<std::array<double, 5>, 3> times{};
    // 各方式を 1 回ずつウォームアップ後、先頭を交代しながら計測。全実行で照合する。
    for (int round = 0; round <= 5; ++round) {
        for (int j = 0; j < 3; ++j) {
            const int k = (round + j) % 3;
            const auto start = Clock::now();
            const auto ans = run(k);
            const auto elapsed = Clock::now() - start;
            if (ans != expected) throw std::runtime_error(name);
            if (round) times[k][round - 1] = std::chrono::duration<double, std::milli>(elapsed).count();
        }
    }
    std::cout << name;
    for (auto& a : times) {
        std::sort(a.begin(), a.end());
        std::cout << ',' << a[2];
    }
    std::cout << ',' << std::accumulate(expected.begin(), expected.end(), 0LL) << '\n';
}

int main() {
    constexpr int m = 200000, q = 200000, n = 150000;
    std::mt19937 rng(20261228);
    std::cout << std::fixed << std::setprecision(3)
              << "case,flat_ms,reset_ms,rollback_ms,checksum\n";

    std::vector<int> delta(m), target(q);
    for (int& x : delta) x = 1 + rng() % 16;
    const int total = std::accumulate(delta.begin(), delta.end(), 0);
    auto sums = [&](int k) {
        int sum = 0;
        auto reset = [&] { sum = 0; };
        auto apply = [&](int i) { sum += delta[i]; };
        auto check = [&](int i) { return sum >= target[i]; };
        const int count = static_cast<int>(target.size());
        if (k == 0) return flat(m, count, reset, apply, check);
        if (k == 1) return parallel_binary_search(m, count, reset, apply, check);
        return parallel_binary_search_rollback(m, count, apply, check,
            [&] { return sum; }, [&](int old) { sum = old; });
    };
    for (int& x : target) x = rng() % (total + 2);
    measure("sum_uniform", sums);
    for (int& x : target) x = rng() % (total / 128);
    measure("sum_early", sums);
    for (int& x : target) x = total - 7 + int(rng() % 9);
    measure("sum_late_or_never", sums);
    target.resize(128);
    for (int& x : target) x = rng() % (total + 2);
    measure("sum_sparse", sums);

    std::vector<std::pair<int, int>> edge(m), query(q);
    for (auto& e : edge) e = {rng() % n, rng() % n};
    for (auto& e : query) e = {rng() % n, rng() % n};
    UnionFind uf(n);
    RollbackUnionFind history(n);
    measure("connectivity", [&](int k) {
        auto reset = [&] { uf.reset(); };
        auto apply = [&](int i) { uf.unite(edge[i].first, edge[i].second); };
        auto check = [&](int i) { return uf.same(query[i].first, query[i].second); };
        if (k == 0) return flat(m, q, reset, apply, check);
        if (k == 1) return parallel_binary_search(m, q, reset, apply, check);
        return parallel_binary_search_rollback(m, q,
            [&](int i) { history.unite(edge[i].first, edge[i].second); },
            [&](int i) { return history.same(query[i].first, query[i].second); },
            [&] { return history.snapshot(); }, [&](auto t) { history.rollback(t); });
    });
}
