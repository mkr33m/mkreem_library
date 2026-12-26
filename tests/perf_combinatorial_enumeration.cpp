// g++ -std=c++17 -O3 -DNDEBUG tests/perf_combinatorial_enumeration.cpp -o perf
// ./perf で愚直解と比較。./perf --bench で同一入力の所要時間と結果を出力。
#include "../Algorithm/combinatorial_enumeration.hpp"

#include <chrono>
#include <iostream>
#include <random>
#include <string>

namespace {
using Row = std::vector<int>;
using Rows = std::vector<Row>;

void check(bool ok) {
    if (!ok) throw std::logic_error("pairing mismatch");
}

// 未使用の要素を枝ごとにコピーし、最小の要素を余らせるか相手を選ぶ。
bool brute(Row left, int pairs, Row& row, Rows& rows, int stop) {
    if (pairs == 0) {
        rows.push_back(row);
        return int(rows.size()) != stop;
    }
    if (int(left.size()) < 2 * pairs) return true;
    const int x = left.front();
    left.erase(left.begin());
    if (!brute(left, pairs, row, rows, stop)) return false;
    for (int j = 0; j < int(left.size()); ++j) {
        Row rest = left;
        rest.erase(rest.begin() + j);
        row.push_back(x);
        row.push_back(left[j]);
        if (!brute(rest, pairs - 1, row, rows, stop)) return false;
        row.pop_back();
        row.pop_back();
    }
    return true;
}

void compare(int n, int pairs, int stop) {
    Row left(n), row;
    std::iota(left.begin(), left.end(), 0);
    Rows expected;
    const bool done = brute(left, pairs, row, expected, stop);
    std::size_t pos = 0;
    auto visit = [&](const Row& a) {
        check(a == expected.at(pos++));
        return int(pos) != stop;
    };
    check(for_each_partial_pairing(n, pairs, visit) == done && pos == expected.size());
    if (2 * pairs != n) return;
    pos = 0;
    Row active;
    auto add = [&](int x, int y) {
        active.push_back(x);
        active.push_back(y);
    };
    auto undo = [&](int x, int y) {
        check(active.size() >= 2 && active.back() == y && active[active.size() - 2] == x);
        active.resize(active.size() - 2);
    };
    check(for_each_pairing(n, add, undo, [&](const Row& a) {
        check(active == a);
        return visit(a);
    }) == done);
    check(pos == expected.size() && active.empty());
    pos = 0;
    check(for_each_pairing(n, visit) == done && pos == expected.size());
}

void regression() {
    for (int n = 0; n <= 10; ++n)
        for (int p = 0; p <= n / 2 + 1; ++p) compare(n, p, 0);
    for (int stop : {1, 2, 3, 4, 15, 16}) compare(6, 3, stop);
    for (int n : {62, 63, 64, 65, 66, 128})
        for (int p : {0, 1, 2, n / 2 - 1, n / 2}) compare(n, p, 200);
    std::mt19937 rng(71419);
    for (int i = 0; i < 300; ++i) {
        int n = rng() % 70;
        int p = i % 2 ? n / 2 : int(rng() % (n / 2 + 1));
        compare(n, p, 1 + rng() % 100);
    }
    for (auto [n, p] : {std::pair{-1, 0}, {4, -1}}) {
        try {
            for_each_partial_pairing(n, p, [](const Row&) {});
            check(false);
        } catch (const std::invalid_argument&) {}
    }
    int active = 0;
    try {
        for_each_pairing(6, [&](int, int) { ++active; }, [&](int, int) { --active; },
                         [](const Row&) { throw std::runtime_error("stop"); });
        check(false);
    } catch (const std::runtime_error&) {
        check(active == 3);
    }
}

template<class Run>
void measure(const char* name, int n, int pairs, int repeats, Run run) {
    using Clock = std::chrono::steady_clock;
    std::uint64_t sum = 0;
    const auto start = Clock::now();
    for (int t = 0; t < repeats; ++t) sum += run(t);
    const auto ms = std::chrono::duration<double, std::milli>(Clock::now() - start).count();
    std::cout << name << " n=" << n << " pairs=" << pairs << " repeats=" << repeats
              << " sum=" << sum << " ms=" << ms << '\n';
}

void benchmark() {
    std::mt19937 rng(12345);
    int weight[64][64];
    for (auto& row : weight) for (int& w : row) w = rng() % 1000000;
    for (int n : {14, 16}) {
        int repeats = n == 14 ? 8 : 1;
        measure("full", n, n / 2, repeats, [&](int t) {
            std::uint64_t sum = 0;
            for_each_pairing(n, [&](const Row& a) { sum += weight[t][a[n - 1]]; });
            return sum;
        });
        // ABC236 D と同じく、辺を追加・削除しながら XOR の最大値を取る。
        measure("xor", n, n / 2, repeats, [&](int t) {
            int value = t, best = 0;
            auto toggle = [&](int x, int y) { value ^= weight[x][y]; };
            for_each_pairing(n, toggle, toggle, [&](const Row&) { best = std::max(best, value); });
            return best;
        });
    }
    // ABC318 D の最大組数と、それより少ない組数の両方を調べる。
    for (auto [n, p] : {std::pair{16, 8}, {15, 7}, {14, 5}, {64, 2}}) {
        measure("partial", n, p, 1, [&](int) {
            int best = 0;
            for_each_partial_pairing(n, p, [&](const Row& a) {
                int score = 0;
                for (int i = 0; i < 2 * p; i += 2) score += weight[a[i]][a[i + 1]];
                best = std::max(best, score);
            });
            return best;
        });
    }
}
} // namespace

int main(int argc, char** argv) {
    if (argc == 2 && std::string(argv[1]) == "--bench") {
        benchmark();
    } else {
        regression();
        std::cout << "pairing tests passed\n";
    }
}
