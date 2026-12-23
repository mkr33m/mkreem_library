// g++ -std=c++17 -O3 -DNDEBUG -I. benchmarks/segtree2d.cpp -o bench
// ./bench [N=50000] [Q=50000] [repeats=1] [case=all]
// case: all / compressed / wide / cluster / samey / dual / pow2 / odd / rect
// 複数回なら初回を捨てて中央値。入力の用意・初期化・結果の検査・破棄は計測外。
#include "DataStructure/CompressedSegtree2D.hpp"
#include "DataStructure/DualSegtree2D.hpp"
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <random>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

namespace {
using I = long long;
using Hash = std::uint64_t;
I add(I a, I b) { return a + b; }
I zero() { return 0; }
using Sparse = CompressedSegtree2D<I, add, zero>;
using Dual = DualSegtree2D<I, add, zero>;

template <class Init, class Run, class Check = Hash (*)(Hash)>
Hash measure(const std::string& name, int count, int repeats, Init init, Run run,
             Check check = [](Hash h) { return h; }, const char* unit = "ns/op") {
    using Clock = std::chrono::steady_clock;
    std::vector<double> times;
    Hash expected = 0;
    const int first = repeats == 1 ? 0 : -1;
    for (int t = first; t < repeats; ++t) {
        auto input = init();
        auto start = Clock::now();
        auto result = run(input);
        auto elapsed = Clock::now() - start;
        Hash h = check(result);
        if (t == first) expected = h;
        else if (h != expected) std::abort();
        if (t >= 0) times.push_back(std::chrono::duration<double, std::nano>(elapsed).count() / count);
    }
    std::sort(times.begin(), times.end());
    std::cout << name << ' ' << std::fixed << std::setprecision(2)
              << (times[(repeats - 1) / 2] + times[repeats / 2]) / 2
              << ' ' << unit << " checksum=" << expected << '\n';
    return expected;
}

void compressed(const std::string& mode, int n, int q, int repeats) {
    using Entry = std::tuple<I, I, I>;
    std::mt19937_64 rng(17142);
    std::vector<Entry> points(n);
    I x = -500000000000LL;
    for (int i = 0; i < n; ++i) {
        x += 2 + I(rng() % 10000000);
        I y = I(rng() % 1000000000000LL) - 500000000000LL;
        I shift = mode == "cluster" && i >= n / 2 ? 1LL << 62 : 0;
        if (mode == "samey") y %= 4; // 7 種類
        points[i] = {x + shift, y + shift, i + 1};
    }
    auto shuffled = points;
    for (int i = n - 1; i > 0; --i) std::swap(shuffled[i], shuffled[rng() % (i + 1)]);
    auto build = [&](const std::string& order, const std::vector<Entry>& entries) {
        measure(mode + ".build_" + order, n, repeats, [&] { return entries; },
                [](auto& input) { return Sparse(std::move(input)); }, [&](const Sparse& tree) {
            if (tree.size() != n || tree.all_prod() != I(n) * (n + 1LL) / 2) std::abort();
            Hash h = 0;
            for (int i = 0; i < n; ++i) {
                auto [px, py] = tree.point(i);
                if (Entry{px, py, tree.get(i)} != points[i]) std::abort();
                h = h * 1000003 + tree.get(i);
            }
            return h;
        }, "ns/point");
    };
    build("sorted", points);
    build("shuffled", shuffled);

    struct Query { I x, y, xl, xr, yl, yr, delta; int id; bool update; };
    std::vector<Query> queries(q);
    Hash ids = 0;
    for (auto& v : queries) {
        int i = rng() % n;
        I px = std::get<0>(points[i]), py = std::get<1>(points[i]);
        I a = std::get<0>(points[rng() % n]), b = std::get<0>(points[rng() % n]);
        I c = std::get<1>(points[rng() % n]), d = std::get<1>(points[rng() % n]);
        v = {px, py, std::min(a, b) - 1, std::max(a, b) + 1, std::min(c, d), std::max(c, d) + 1,
             I(rng() % 2001) - 1000, i, bool(rng() & 1)};
        ids = ids * 1000003 + i;
    }
    Sparse tree(std::move(points));
    Hash found = measure(mode + ".id", q, repeats, [&] { return &tree; }, [&](auto t) {
        Hash h = 0;
        for (const auto& v : queries) h = h * 1000003 + t->id(v.x, v.y);
        return h;
    });
    if (ids != found) std::abort();
    // 初期値の入った木をそのまま使い、全クエリを長方形の積にする。
    measure(mode + ".prod", q, repeats, [&] { return &tree; }, [&](auto t) {
        Hash h = 0;
        for (const auto& v : queries) h = h * 1000003 + t->prod(v.xl, v.xr, v.yl, v.yr);
        return h;
    });
    auto mixed = [&](const std::string& name, auto update) {
        return measure(mode + "." + name, q, repeats, [&] { tree.clear(); return &tree; }, [&](auto t) {
            Hash h = 0;
            for (const auto& v : queries) {
                if (v.update) update(*t, v);
                else h = h * 1000003 + t->prod(v.xl, v.xr, v.yl, v.yr);
            }
            return h * 1000003 + t->all_prod();
        });
    };
    Hash coord = mixed("add_prod", [](Sparse& t, const Query& v) { t.add(v.x, v.y, v.delta); });
    Hash by_id = mixed("add_id_prod", [](Sparse& t, const Query& v) { t.add(v.id, v.delta); });
    if (coord != by_id) std::abort();
}

void dual(const std::string& mode, int h, int w, int q, int repeats) {
    std::mt19937 rng(87354);
    struct Query { int l, r, a, b, i, j, delta, type; };
    std::vector<Query> queries(q);
    for (auto& v : queries) {
        int l = rng() % h, r = rng() % h, a = rng() % w, b = rng() % w;
        v = {std::min(l, r), std::max(l, r) + 1, std::min(a, b), std::max(a, b) + 1,
             int(rng() % h), int(rng() % w), int(rng() % 2001) - 1000, int(rng() % 4)};
    }
    // 通常は apply/get が 1:1。set を含めると apply/get/set が 1:1:2。
    Dual tree(h, w);
    for (bool set : {false, true}) {
        measure(mode + (set ? ".set_heavy" : ".apply_get"), q, repeats,
                [&] { tree.clear(); return &tree; }, [&](auto t) {
            Hash hash = 0;
            for (const auto& v : queries) {
                if (set && v.type >= 2) t->set(v.i, v.j, v.delta);
                else if (v.type & 1) hash = hash * 1000003 + t->get(v.i, v.j);
                else t->apply(v.l, v.r, v.a, v.b, v.delta);
            }
            return hash;
        });
    }
    Hash ref = 0;
    for (int i = 0; i < h; ++i)
        for (int j = 0; j < w; ++j) ref = ref * 1000003 + tree.get(i, j);
    Hash actual = measure(mode + ".materialize", h * w, repeats, [&] { return &tree; },
                          [](auto t) { return t->materialize(); }, [](const auto& grid) {
        Hash hash = 0;
        for (const auto& row : grid)
            for (I x : row) hash = hash * 1000003 + x;
        return hash;
    }, "ns/cell");
    if (ref != actual) std::abort();
}
} // namespace

int main(int argc, char** argv) {
    int n = argc > 1 ? std::atoi(argv[1]) : 50000;
    int q = argc > 2 ? std::atoi(argv[2]) : 50000;
    int repeats = argc > 3 ? std::atoi(argv[3]) : 1;
    std::string mode = argc > 4 ? argv[4] : "all";
    if (n <= 0 || q <= 0 || repeats <= 0) return 1;
    std::cout << "N=" << n << " Q=" << q << " repeats=" << repeats << " case=" << mode << '\n';
    bool ran = false;
    for (std::string name : {"wide", "cluster", "samey"}) {
        if (mode == "all" || mode == "compressed" || mode == name) {
            compressed(name, n, q, repeats);
            ran = true;
        }
    }
    if (mode == "all" || mode == "dual" || mode == "pow2") {
        dual("pow2", 256, 256, q, repeats);
        ran = true;
    }
    if (mode == "all" || mode == "dual" || mode == "odd") {
        dual("odd", 251, 263, q, repeats);
        ran = true;
    }
    if (mode == "all" || mode == "dual" || mode == "rect") {
        dual("rect", 127, 2053, q, repeats);
        ran = true;
    }
    return ran ? 0 : 1;
}
