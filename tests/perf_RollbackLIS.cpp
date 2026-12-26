// g++ -std=c++17 -O3 -DNDEBUG tests/perf_RollbackLIS.cpp -o rollback_lis
// 引数なしで愚直比較、--check で比較用入力の出力確認、--bench で同じ入力を計測する。
#include "../Algorithm/RollbackLIS.hpp"
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <functional>
#include <iostream>
#include <limits>
#include <numeric>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
void check(bool ok) {
    if (!ok) throw std::logic_error("RollbackLIS mismatch");
}

// 各操作の後、残った列の全ての終点について二重ループの DP で求め直す。
template<bool Strict, class T, class Compare>
void random_test(const std::vector<T>& values, Compare comp) {
    std::mt19937 rng(165);
    RollbackLIS<T, Strict, Compare> lis(comp);
    std::vector<T> a;
    for (int step = 0; step < 10000; ++step) {
        int op = int(rng() % 16), last = 0;
        const bool push = a.empty() || (op < 11 && a.size() < 64);
        if (push) {
            T x = values[rng() % values.size()];
            a.push_back(x);
            last = lis.push(x);
        } else if (op < 13) {
            lis.pop();
            a.pop_back();
        } else if (op < 15) {
            int mark = int(rng() % (a.size() + 1));
            lis.rollback(mark);
            a.resize(mark);
        } else {
            lis.clear();
            a.clear();
        }
        std::vector<int> dp(a.size(), 1);
        std::vector<T> tails;
        for (int i = 0; i < int(a.size()); ++i) {
            for (int j = 0; j < i; ++j) {
                if (Strict ? comp(a[j], a[i]) : !comp(a[i], a[j]))
                    dp[i] = std::max(dp[i], dp[j] + 1);
            }
            if (dp[i] > int(tails.size())) tails.push_back(a[i]);
            else if (comp(a[i], tails[dp[i] - 1])) tails[dp[i] - 1] = a[i];
        }
        if (push) check(last == dp.back());
        check(lis.size() == int(a.size()) && lis.snapshot() == int(a.size()));
        check(lis.empty() == a.empty() && lis.length() == int(tails.size()) && lis.tails() == tails);
    }
}

void regression() {
    using Limits = std::numeric_limits<long long>;
    const std::vector<long long> values{Limits::lowest(), -1, 0, 1, Limits::max()};
    random_test<true>(values, std::less<>());
    random_test<false>(values, std::greater<>());
    random_test<true, int>({-1, 0, 1}, std::greater<>());
    random_test<false, bool>({false, true}, std::less<>());
    random_test<true, double>({-1.5, 0, 2.5}, std::less<>());

    // 位置 0 の置換と末尾追加を混ぜ、比較で同値でも元の要素を復元する。
    struct Key {
        int value, id;
        Key(int v, int i) : value(v), id(i) {}
    };
    auto cmp = [](const Key& a, const Key& b) { return a.value < b.value; };
    RollbackLIS<Key, true, decltype(cmp)> lis(cmp);
    lis.reserve(1);
    lis.push({0, 1});
    int mark = lis.snapshot();
    lis.push({0, 2});
    lis.push({1, 3});
    lis.rollback(lis.snapshot());
    check(lis.length() == 2 && lis.tails()[0].id == 2);
    lis.rollback(mark);
    check(lis.length() == 1 && lis.tails()[0].id == 1);
    lis.push(lis.tails()[0]);
    lis.rollback(0);
    check(lis.empty() && lis.tails().empty());
}

// 二分木の DFS は入退場順を事前に作り、経路上の操作だけを比較する。
template<class T>
void run(const char* name, const std::vector<T>& a, const std::vector<int>& order, bool timed) {
    RollbackLIS<T> lis;
    lis.reserve(int(a.size()));
    std::uint64_t checksum = 0;
    using Clock = std::chrono::steady_clock;
    auto start = timed ? Clock::now() : Clock::time_point{};
    for (int rep = 0; rep < (timed ? 10 : 1); ++rep) {
        for (int v : order) {
            if (v < 0) {
                lis.pop();
            } else {
                int last = lis.push(a[v]);
                checksum += 31ULL * last + lis.length();
            }
        }
        lis.rollback(0);
        check(lis.empty() && lis.tails().empty());
    }
    auto stop = timed ? Clock::now() : Clock::time_point{};
    std::cout << name << ' ' << checksum;
    if (timed) std::cout << ' ' << std::chrono::duration<double, std::milli>(stop - start).count() << " ms";
    std::cout << '\n';
}

void workloads(bool timed) {
    constexpr int n = 200000;
    std::vector<int> a(n), path(n), tree;
    std::iota(path.begin(), path.end(), 0);
    auto dfs = [&](auto&& self, int v) -> void {
        if (v >= n) return;
        tree.push_back(v);
        self(self, 2 * v + 1);
        self(self, 2 * v + 2);
        tree.push_back(-1);
    };
    dfs(dfs, 0);
    std::mt19937 rng(165);
    for (int& x : a) x = int(rng() % 1000000000);
    run("tree-random", a, tree, timed);
    run("path-random", a, path, timed);
    std::vector<long long> wide(a.begin(), a.end());
    for (auto& x : wide) x *= 1000000007LL;
    run("path-random64", wide, path, timed);
    for (int& x : a) x %= 16;
    run("path-duplicates", a, path, timed);
    a = path;
    run("path-increasing", a, path, timed);
    std::reverse(a.begin(), a.end());
    run("path-decreasing", a, path, timed);
}
} // namespace

int main(int argc, char** argv) {
    if (argc == 1) regression();
    else if (argc == 2 && std::string(argv[1]) == "--check") workloads(false);
    else if (argc == 2 && std::string(argv[1]) == "--bench") workloads(true);
    else return 1;
}
