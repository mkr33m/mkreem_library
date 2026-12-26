#include "../Graph/OfflineDynamicConnectivity.hpp"
#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <random>
#include <string>

namespace {
void check(bool ok) {
    if (!ok) std::abort();
}

// Sum に減算や数値型への変換を要求しない。
struct AddOnly {
    long long value;
    AddOnly(long long x = 0) : value(x) {}
    void operator+=(const AddOnly& x) { value += x.value; }
    bool operator==(const AddOnly& x) const { return value == x.value; }
};

template <class Sum>
void compare() {
    std::mt19937 rng(87463);
    for (int trial = 0; trial < 100; ++trial) {
        int n = 1 + rng() % 15;
        std::vector<Sum> weights(n), expected;
        for (auto& w : weights) w = Sum(int(rng() % 51) - 25);
        OfflineDynamicConnectivity dc(weights);
        std::vector<std::vector<int>> count(n, std::vector<int>(n));
        std::vector<int> snapshots;
        int active = 0;
        for (int t = 0; t < 300; ++t) {
            int u = rng() % n, v = rng() % n;
            auto& c = count[std::min(u, v)][std::max(u, v)];
            int op = rng() % 10;
            if (op < 2) {
                dc.add_edge(u, v);
                if (c++ == 0 && u != v) ++active;
            } else if (op < 5) {
                check(dc.remove_edge(v, u) == (c > 0));
                if (c && --c == 0 && u != v) --active;
            } else if (op < 7) {
                Sum delta(int(rng() % 101) - 50);
                dc.add_value(v, delta);
                weights[v] += delta;
            } else {
                std::vector<int> queue{u};
                std::vector<bool> seen(n);
                seen[u] = true;
                Sum total{};
                for (std::size_t i = 0; i < queue.size(); ++i) {
                    int a = queue[i];
                    total += weights[a];
                    for (int b = 0; b < n; ++b) {
                        if (!seen[b] && (count[a][b] || count[b][a])) {
                            queue.push_back(b);
                            seen[b] = true;
                        }
                    }
                }
                int id = int(expected.size());
                if (op == 7) {
                    check(dc.query(u, v) == id);
                    expected.emplace_back(bool(seen[v]));
                } else if (op == 8) {
                    check(dc.query_size(u) == id);
                    expected.emplace_back(int(queue.size()));
                } else {
                    check(dc.query_sum(u) == id);
                    expected.push_back(total);
                }
                snapshots.push_back(active);
            }
            if (t == 125) check(dc.solve() == expected);
        }
        check(dc.solve() == expected);
        int calls = 0;
        dc.for_each_query([&](int i, const RollbackUnionFind& uf) {
            check(i == calls++ && uf.snapshot() == std::size_t(snapshots[i]));
        });
        check(calls == dc.query_count());
    }
}

void boundaries() {
    OfflineDynamicConnectivity dc(4);
    dc.add_edge(0, 1);
    dc.add_edge(2, 3);
    check(dc.remove_edge(3, 2));
    auto copy = dc;
    dc.add_edge(1, 0);
    dc.add_edge(2, 3);
    dc.add_edge(1, 2);
    dc.add_value(3, 5);
    dc.query_sum(0);
    check(dc.remove_edge(0, 1) && dc.remove_edge(2, 1));
    dc.add_value(2, -10);
    dc.query_sum(1);
    dc.query_sum(3);
    check(dc.remove_edge(3, 2));
    dc.query_sum(3);
    dc.query_sum(2);
    dc.add_value(0, 42);
    check(dc.solve() == std::vector<long long>({5, 0, -5, 5, -10}));
    copy.query_size(0);
    check(copy.solve() == std::vector<long long>({2}));
    dc = copy;
    dc.add_edge(1, 2);
    dc.query_size(0);
    check(dc.solve() == std::vector<long long>({2, 3}));

    constexpr auto lo = std::numeric_limits<long long>::min();
    constexpr auto hi = std::numeric_limits<long long>::max();
    OfflineDynamicConnectivity limits(std::vector<long long>{lo, hi});
    limits.query_sum(0);
    limits.add_edge(1, 0);
    limits.query_sum(1);
    limits.add_value(0, 1);
    limits.query_sum(0);
    check(limits.remove_edge(0, 1));
    limits.query_sum(1);
    limits.query_sum(0);
    check(limits.solve() == std::vector<long long>({lo, -1, 0, hi, lo + 1}));
}

// 同じ操作列を生成してから登録と solve を別々に計る。引数なしなら正当性検査だけ。
struct Operation { int type, u, v; };

void benchmark(const std::string& name) {
    constexpr int n = 60000, rounds = 100000;
    std::mt19937 rng(731);
    std::vector<Operation> ops;
    int window = name == "long" ? rounds / 2 : name == "mixed" ? n / 2 : 8;
    std::vector<std::pair<int, int>> live(window);
    for (int i = 0; i < rounds; ++i) {
        auto& [u, v] = live[i % window];
        if (name != "values") {
            if (i >= window) {
                ops.push_back({1, v, u});
                if (name == "multi") ops.push_back({1, u, v});
            }
            if (name != "multi" || i < window) {
                u = rng() % n;
                v = rng() % n;
            }
            ops.push_back({0, u, v});
            if (name == "multi") ops.push_back({0, v, u});
        }
        if (name == "values" || name == "mixed") {
            ops.push_back({2, int(rng() % n), int(rng() % 201) - 100});
            ops.push_back({3, int(rng() % n), 0});
        } else {
            ops.push_back({4, u, 0});
        }
    }
    OfflineDynamicConnectivity dc(std::vector<long long>(n, 1));
    using Clock = std::chrono::steady_clock;
    using Ms = std::chrono::duration<double, std::milli>;
    auto start = Clock::now();
    for (auto [type, u, v] : ops) {
        if (type == 0) dc.add_edge(u, v);
        else if (type == 1) check(dc.remove_edge(u, v));
        else if (type == 2) dc.add_value(u, v);
        else if (type == 3) dc.query_sum(u);
        else dc.query_size(u);
    }
    auto registered = Clock::now();
    auto answers = dc.solve();
    auto solved = Clock::now();
    std::uint64_t hash = 0;
    for (auto x : answers) hash = hash * 1000003 + x;
    std::cout << name << " register " << Ms(registered - start).count()
              << " ms solve " << Ms(solved - registered).count()
              << " ms checksum " << hash << '\n';
}
} // namespace

template class OfflineDynamicConnectivity<AddOnly>;

int main(int argc, char** argv) {
    if (argc == 2 && std::string(argv[1]) == "--bench") {
        for (auto name : {"short", "long", "multi", "values", "mixed"}) benchmark(name);
        return 0;
    }
    boundaries();
    compare<long long>();
    compare<short>();
    compare<unsigned>();
    compare<AddOnly>();
}
