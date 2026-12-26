// g++ -std=c++17 -O3 -DNDEBUG -Iac-library tests/perf_LazySegtree_arith_add.cpp -o arith_add
// 引数なしで回帰テスト、--check で比較用入力の照合、--bench で操作列だけを計測する。
#include "../DataStructure/LazySegtree_arith_add.hpp"

#include <algorithm>
#include <chrono>
#include <climits>
#include <cstdint>
#include <iostream>
#include <numeric>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
using Tree = arith_add::LazySegtree_arith<ll>;
using arith_add::F;
using arith_add::S;

void check(S got, S expected) {
    if (got.sum != expected.sum || got.l != expected.l || got.r != expected.r)
        throw std::logic_error("LazySegtree_arith_add mismatch");
}

void boundaries() {
    const auto empty = arith_add::e();
    check(arith_add::mapping({LLONG_MIN, LLONG_MAX}, empty), empty);
    check(arith_add::mapping({1, 2}, {42, 3, 3}), {42, 3, 3});
    // 木を確保せずに長さの上限を検査する。係数を掛けた二項が ll を超えて相殺する場合も含む。
    constexpr int n = 1 << 29;
    check(arith_add::mapping({64, 31}, {n - 1, 0, n}), {LLONG_MAX, 0, n});
    check(arith_add::mapping({-64, -32}, {0, 0, n}), {LLONG_MIN, 0, n});
    check(arith_add::mapping({128, -64LL * (n - 1)}, {7, 0, n}), {7, 0, n});
    check(arith_add::mapping({128, -64LL * n}, {7, 1, n}), {7, 1, n});
    check(arith_add::mapping({0, LLONG_MAX}, {LLONG_MIN, 0, 2}), {LLONG_MAX - 1, 0, 2});

    Tree t(5);
    t.apply(5, 5, {LLONG_MIN, LLONG_MAX});
    t.apply(2, 4, {1LL << 62, 0});
    check(t.get(3), {1LL << 62, 3, 4});
    t.apply_idx(2, 4, {-(1LL << 62) + 1, LLONG_MAX - 2});
    check(t.prod(2, 4), {-1, 2, 4});
    check(t.get(2), {-1, 2, 3});
    check(t.get(3), {0, 3, 4});
}

void regression() {
    std::mt19937 rng(53731);
    for (int n : {0, 1, 2, 3, 7, 8, 9, 31, 32, 33, 127, 128, 129, 513}) {
        std::vector<ll> v(n);
        for (ll& x : v) x = int(rng() % 201) - 100;
        Tree t(v);
        auto range = [&]() {
            int l = rng() % (n + 1), r = rng() % (n + 1);
            return std::minmax({l, r});
        };
        auto expected = [&](int l, int r) {
            if (l == r) return arith_add::e();
            return S{std::accumulate(v.begin() + l, v.begin() + r, 0LL), l, r};
        };
        for (int step = 0; step < 1000; ++step) {
            auto [l, r] = range();
            if (step % 7 == 0) {
                l = 0;
                r = n;
            }
            const F f{step % 3 == 0 ? 0 : int(rng() % 101) - 50, int(rng() % 201) - 100};
            if (step % 2) t.apply(l, r, f);
            else t.apply_idx(l, r, f);
            for (int i = l; i < r; ++i) v[i] += f.a * (step % 2 ? i - l : i) + f.b;
            check(t.all_prod(), expected(0, n));
            auto [a, b] = range();
            check(t.prod(a, b), expected(a, b));
            if (a < n) check(t.get(a), {v[a], a, a + 1});
        }
    }
}

void workload(const std::string& name, bool timed) {
    constexpr int n = 200000, q = 200000;
    struct Query { int type, l, r; F f; };
    std::mt19937 rng(91823);
    std::vector<Query> queries(q);
    for (auto& x : queries) {
        x.l = rng() % n;
        x.r = rng() % n;
        if (name == "short") x.r = x.l + x.r % std::min(n - x.l, 64);
        if (x.l > x.r) std::swap(x.l, x.r);
        ++x.r;
        // 0 は相対添字、1 は絶対添字で加算。残りは区間和。
        x.type = rng() % (name == "read-heavy" ? 20 : 4);
        x.f = {int(rng() % 11) - 5, int(rng() % 2001) - 1000};
        if (name == "constant") x.f.a = 0;
    }
    Tree t(n);
    std::uint64_t checksum = 0;
    using Clock = std::chrono::steady_clock;
    const auto start = timed ? Clock::now() : Clock::time_point{};
    for (const auto& x : queries) {
        if (x.type == 0) t.apply(x.l, x.r, x.f);
        else if (x.type == 1) t.apply_idx(x.l, x.r, x.f);
        else checksum = 31 * checksum + std::uint64_t(t.prod(x.l, x.r).sum);
    }
    const auto end = timed ? Clock::now() : Clock::time_point{};
    std::cout << name << " checksum=" << (checksum ^ std::uint64_t(t.all_prod().sum));
    if (timed) std::cout << " ms=" << std::chrono::duration<double, std::milli>(end - start).count();
    std::cout << '\n';
}
} // namespace

int main(int argc, char** argv) {
    if (argc == 1) {
        boundaries();
        regression();
        return 0;
    }
    const std::string mode = argv[1];
    if (argc != 2 || (mode != "--check" && mode != "--bench")) return 1;
    for (const char* name : {"mixed", "constant", "short", "read-heavy"})
        workload(name, mode == "--bench");
}
