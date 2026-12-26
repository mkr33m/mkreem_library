// g++ -std=c++17 -O3 -DNDEBUG tests/perf_RollbackMo.cpp -o rollback
// 引数なしで愚直解と比較。--bench [seed] で各入力を 1 回ずつ計測する。
#include "../Algorithm/RollbackMo.hpp"
#include <chrono>
#include <climits>
#include <iostream>
#include <random>
#include <stdexcept>
#include <string>
#include <tuple>

namespace {
using Range = std::pair<int, int>;
using Clock = std::chrono::steady_clock;
using Ms = std::chrono::duration<double, std::milli>;

void check(bool ok) {
    if (!ok) throw std::logic_error("RollbackMo mismatch");
}

Range interval(std::mt19937& rng, int n) {
    int l = rng() % (unsigned(n) + 1), r = rng() % (unsigned(n) + 1);
    if (l > r) std::swap(l, r);
    return {l, r};
}

void regression() {
    std::mt19937 rng(17839);
    // Q=4097 では ID が 13 ビット。座標が 25 ビットならちょうど収まり、26 ビットなら別配列。
    for (int n : {0, 1, 37, 255, 256, 1025, 131073, (1 << 25) - 1, 1 << 25, INT_MAX}) {
        for (int count : {0, 1, 2, 4095, 4096, 4097, 8193}) {
            std::vector<Range> qs;
            int first = n;
            for (int i = 0; i < count; ++i) {
                auto [l, r] = interval(rng, n);
                if (i % 7 == 0) r = n;
                if (i % 11 == 0) l = r;
                first = std::min(first, l);
                qs.emplace_back(l, r);
            }
            if (n <= 1025) {
                std::vector<int> a(n), expected;
                for (int& x : a) x = rng() % 1000;
                int best = INT_MAX;
                RollbackMo mo(n, [&](int i) { best = std::min(best, a.at(i)); },
                              [&] { return best; }, [&](int x) { best = x; });
                for (auto [l, r] : qs) {
                    mo.add_query(l, r);
                    expected.push_back(l == r ? INT_MAX : *std::min_element(a.begin() + l, a.begin() + r));
                }
                check(mo.solve_all([&] { return best; }) == expected && best == INT_MAX);
            }
            for (auto mode : {RollbackMode::Add, RollbackMode::Delete}) {
                const bool add = mode == RollbackMode::Add;
                // [l,r) 内の i+1 の和。大きな座標でも配列を確保せずに検査する。
                auto sum = [](int l, int r) { return (1LL + l + r) * (r - l) / 2; };
                const long long initial = add ? 0 : sum(0, n);
                long long value = initial;
                RollbackMo mo(n, [&](int l, int r) {
                    check(0 <= l && l < r && r <= n);
                    value += add ? sum(l, r) : -sum(l, r);
                }, [&] { return value; }, [&](long long x) { value = x; }, mode);
                for (auto [l, r] : qs) mo.add_query(l, r);
                for (int width : {0, 1, 13, 256, 257, INT_MAX}) {
                    mo.set_block_size(width);
                    std::vector<int> hits(count);
                    std::tuple<int, int, int> previous{-1, 0, 0};
                    mo.solve_batch([&](int id) {
                        check(0 <= id && id < count && ++hits[id] == 1);
                        auto [l, r] = qs[id];
                        check(value == sum(l, r));
                        if (width) {
                            auto current = std::tuple{(l - first) / width, add ? r : -r, add ? -l : l};
                            check(previous <= current);
                            previous = current;
                        }
                    });
                    check(value == initial && std::count(hits.begin(), hits.end(), 1) == count);
                }
            }
        }
    }
}

template<bool Batch, class Change, class T, class Save, class Rollback>
void measure(const char* name, int n, const std::vector<Range>& qs, RollbackMode mode,
             Change change, const T& value, Save snapshot, Rollback rollback) {
    Clock::time_point ordered{};
    auto save = [&] {
        if (ordered == Clock::time_point{}) ordered = Clock::now();
        return snapshot();
    };
    RollbackMo mo(n, change, save, rollback, mode);
    mo.reserve(int(qs.size()));
    for (auto [l, r] : qs) mo.add_query(l, r);
    std::vector<T> ans(qs.size());
    auto out = [&](int id) { ans[id] = value; };
    const auto start = Clock::now();
    if constexpr (Batch) mo.solve_batch(out);
    else mo.solve(out);
    const auto stop = Clock::now();
    std::uint64_t checksum = 0;
    for (T x : ans) checksum = 31 * checksum + x;
    std::cout << name << " n=" << n << " q=" << qs.size()
              << " first_save_ms=" << Ms(ordered - start).count()
              << " total_ms=" << Ms(stop - start).count() << " checksum=" << checksum << '\n';
}

void benchmark(unsigned seed) {
    std::mt19937 rng(seed);
    for (int n : {200000, 500000}) {
        std::vector<int> a(n);
        for (int& x : a) x = rng() % 1000000;
        std::vector<long long> prefix(n + 1);
        for (int i = 0; i < n; ++i) prefix[i + 1] = prefix[i] + a[i];
        std::vector<Range> qs(n);
        for (auto& q : qs) q = interval(rng, n);
        int minimum = INT_MAX;
        auto rmq = [&](const char* name) {
            measure<false>(name, n, qs, RollbackMode::Add,
                           [&](int i) { minimum = std::min(minimum, a[i]); }, minimum,
                           [&] { return minimum; }, [&](int x) { minimum = x; });
            check(minimum == INT_MAX);
        };
        rmq("random-min");
        long long sum = prefix[n];
        auto save = [&] { return sum; };
        auto rollback = [&](long long x) { sum = x; };
        measure<false>("random-del", n, qs, RollbackMode::Delete,
                       [&](int i) { sum -= a[i]; }, sum, save, rollback);
        auto remove = [&](int l, int r) { sum -= prefix[r] - prefix[l]; };
        measure<true>("random-batch", n, qs, RollbackMode::Delete, remove, sum, save, rollback);
        if (n == 200000) {
            std::vector<int> freq(1000000), history;
            history.reserve(n);
            int best = 0;
            auto add = [&](int i) {
                history.push_back(a[i]);
                best = std::max(best, ++freq[a[i]]);
            };
            measure<false>("random-mode-count", n, qs, RollbackMode::Add, add, best,
                           [&] { return std::pair{history.size(), best}; },
                           [&](auto token) {
                               while (history.size() > token.first) {
                                   --freq[history.back()];
                                   history.pop_back();
                               }
                               best = token.second;
                           });
            check(history.empty() && best == 0);
        }
        for (auto& [l, r] : qs) r = std::min(n, l + int(rng() % 257));
        rmq("short-min");
        for (auto& [l, r] : qs) r = n;
        measure<true>("suffix-batch", n, qs, RollbackMode::Delete, remove, sum, save, rollback);
        check(sum == prefix[n]);
    }
}
} // namespace

int main(int argc, char** argv) {
    if (argc == 1) regression();
    else if (argc <= 3 && std::string(argv[1]) == "--bench")
        benchmark(argc == 3 ? std::stoul(argv[2]) : 17839);
    else return 1;
}
