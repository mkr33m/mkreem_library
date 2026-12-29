#include "../DataStructure/LinkCutTree.hpp"
#include "../DataStructure/OfflineDynamicTreePath.hpp"
#include "../DataStructure/OfflineDynamicForestSum.hpp"
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <numeric>
#include <random>
#include <utility>
#include <vector>

#define CHECK(c) do { if (!(c)) { std::cerr << __LINE__ << ": " #c "\n"; std::abort(); } } while (false)
using I = long long;
using A = std::pair<I, I>;
I add(I x, I y) { return x + y; }
I zero() { return 0; }
I neg(I x) { return -x; }
A then(A x, A y) {
    constexpr I mod = 998244353;
    return {x.first * y.first % mod, (x.second * y.first + y.second) % mod};
}
A id() { return {1, 0}; }
using Sum = OfflineDynamicTreePath<I, add, zero, true>;

void run(int n, int stem, int q) {
    std::mt19937 rng(15873 + n + stem);
    auto pick = [&](int k) { return int(rng() % k); };
    auto affine = [&] { return A{pick(998244352) + 1, pick(998244353)}; };
    std::vector<I> a(n), path, part;
    std::vector<A> b(n), ordered;
    std::vector<int> order(n);
    std::iota(order.begin(), order.end(), 0);
    std::shuffle(order.begin(), order.end(), rng);
    std::vector<std::pair<int, int>> edges;
    for (int i = 0; i < n; ++i) {
        a[i] = I(pick(2000000001)) - 1000000000;
        b[i] = affine();
        if (i) edges.emplace_back(order[i], order[i < stem ? i - 1 : pick(i)]);
    }
    std::shuffle(edges.begin(), edges.end(), rng);
    Sum sum(a, edges);
    OfflineDynamicTreePath<A, then, id> comp(b, edges);
    OfflineDynamicForestSum<I> forest(a);
    LinkCutTreeGroup<I, add, zero, neg> live(a);
    LinkCutTree<A, then, id> maps(b);
    sum.reserve(q); comp.reserve(q); forest.reserve(q);
    CHECK(sum.solve().empty() && comp.solve().empty() && forest.solve().empty());
    auto component = [&](int v) {
        CHECK(forest.query_sum(v) == int(part.size()));
        part.push_back(live.component_prod(v));
    };
    auto link = [&](int x, int y) {
        CHECK(live.link(x, y) && maps.link(x, y));
        forest.link(x, y);
    };
    for (auto [x, y] : edges) link(x, y);
    auto query = [&](int x, int y) {
        CHECK(sum.query_prod(x, y) == int(path.size()));
        CHECK(comp.query_prod(x, y) == int(ordered.size()));
        auto cost = live.path_prod(x, y);
        auto product = maps.path_prod(x, y);
        path.push_back(live.prod(x, y));
        ordered.push_back(maps.prod(x, y));
        CHECK(cost == path.back() && product == ordered.back());
    };
    auto check = [&] {
        CHECK(sum.solve() == path);
        CHECK(comp.solve() == ordered);
        CHECK(forest.solve() == part);
    };
    for (int i = 0; i < q; ++i) {
        int t = pick(3), u = pick(n), v = pick(n);
        if (!t && n > 1) {
            int k = pick(stem ? stem - 1 : n - 1);
            auto [x, y] = stem ? std::make_pair(order[k], order[k + 1]) : edges[k];
            if (pick(2)) std::swap(x, y);
            auto side = live.edge_side_prod(x, y);
            forest.query_subtree_sum(x, y);
            part.push_back(live.subtree_prod(x, y));
            CHECK(part.back() == side);
            forest.query_subtree_sum(y, x);
            part.push_back(live.subtree_prod(y, x));
            CHECK(live.cut(y, x) && maps.cut(x, y));
            forest.cut(x, y);
            component(x); component(y);
            if (stem) {
                int flip = pick(4);
                if (flip & 1) std::reverse(order.begin(), order.begin() + k + 1);
                if (flip & 2) std::reverse(order.begin() + k + 1, order.begin() + stem);
                u = order[k]; v = order[k + 1];
            } else {
                u = x; v = y;
                for (int j = 0; j < 8; ++j) {
                    int w = pick(n);
                    if (live.connected(x, w)) u = w;
                    else v = w;
                }
                edges[k] = {u, v};
            }
            if (pick(2)) std::swap(u, v);
            sum.relink(x, y, u, v); comp.relink(x, y, u, v);
            link(u, v);
        } else if (t == 1) {
            I delta = I(pick(2000000001)) - 1000000000;
            a[u] += delta;
            A f = affine();
            if (i % 101 == 0) f.first = 0;
            sum.set(u, a[u]); live.set(u, a[u]); forest.add(u, delta);
            comp.set(u, f); maps.set(u, f);
        } else {
            query(u, v); query(v, u); component(v);
            if (i % 13 == 0) query(u, u);
        }
        if (i == q / 2) check();
    }
    check(); check();
}

// 減算を持たない型では縮約を用いる。整数型でも同じ結果になることを確認する。
struct Count {
    I x = 0;
    void operator+=(const Count& other) { x += other.x; }
};

void compare_sums() {
    std::mt19937 rng(34053);
    for (int n : {1, 2, 17, 97, 1000}) {
        OfflineDynamicForestSum<I> sums(std::vector<I>(n, 1));
        OfflineDynamicForestSum<Count> counts(std::vector<Count>(n, {1}));
        LinkCutTreeGroup<I, add, zero, neg> live(std::vector<I>(n, 1));
        std::vector<I> expected;
        std::vector<std::pair<int, int>> edges;
        for (int k = 0; k < 16000; ++k) {
            int u = int(rng() % n), v = int(rng() % n);
            int type = int(rng() % 9);
            if (type < 4) {
                if (live.link(u, v)) {
                    edges.emplace_back(u, v);
                    sums.link(u, v);
                    counts.link(u, v);
                }
            } else if (type < 7 && !edges.empty()) {
                int i = int(rng() % edges.size());
                auto [x, y] = edges[i];
                if (rng() & 1) std::swap(x, y);
                if (type == 6) {
                    sums.query_subtree_sum(x, y);
                    counts.query_subtree_sum(x, y);
                    auto side = live.edge_side_prod(x, y);
                    expected.push_back(live.subtree_prod(x, y));
                    CHECK(side == expected.back());
                } else {
                    CHECK(live.cut(x, y));
                    sums.cut(x, y);
                    counts.cut(x, y);
                    edges[i] = edges.back();
                    edges.pop_back();
                }
            } else if (type == 7) {
                sums.query_sum(u);
                counts.query_sum(u);
                expected.push_back(live.component_prod(u));
            } else {
                I x = int(rng() % 100001) - 50000;
                sums.add(u, x);
                counts.add(u, {x});
                live.set(u, live.get(u) + x);
            }
        }
        auto compressed = counts.solve();
        CHECK(sums.solve() == expected && compressed.size() == expected.size());
        for (int k = 0; k < int(expected.size()); ++k) CHECK(compressed[k].x == expected[k]);
    }
}

int main() {
    compare_sums();

    // 次数の高い頂点で古い辺から切り、期限探索の上限を超えた場合を確認する。
    OfflineDynamicForestSum<I> star(std::vector<I>(2048, -2));
    for (int i = 1; i < 2048; ++i) star.link(0, i);
    std::vector<I> answer;
    for (int i = 1; i < 2048; ++i) {
        star.cut(i, 0);
        star.query_sum(0);
        answer.push_back(-2LL * (2048 - i));
    }
    CHECK(star.solve() == answer);

    constexpr I lo = std::numeric_limits<I>::min(), hi = std::numeric_limits<I>::max();
    OfflineDynamicForestSum<I> signed_values({lo, hi});
    signed_values.link(0, 1);
    signed_values.query_sum(0);
    signed_values.query_subtree_sum(1, 0);
    signed_values.query_subtree_sum(0, 1);
    CHECK(signed_values.solve() == std::vector<I>({-1, lo, hi}));
    OfflineDynamicTreePath<I, monoid::Sum<I>::op, monoid::Sum<I>::e, true>
        extremes({lo, 0, 0}, {{0, 1}, {1, 2}});
    extremes.relink(1, 2, 0, 2);
    extremes.set(0, hi);
    extremes.query_prod(2, 1);
    extremes.set(0, lo);
    extremes.query_prod(2, 1);
    CHECK(extremes.solve() == std::vector<I>({hi, lo}));
    CHECK(Sum({}, {}).solve().empty());
    for (int n : {1, 2, 7, 73, 512}) run(n, 0, 2400);
    run(64, 2, 3000);
    run(1024, 320, 6000);
    run(8192, 8192, 3000);
    run(9216, 8192, 4000);
    // 固定の枝内で合流する問い合わせと、核上で合流する問い合わせ。
    Sum twig({1, 2, 3, 4, 5, 6}, {{0, 1}, {1, 2}, {1, 3}, {3, 4}, {3, 5}});
    twig.relink(0, 1, 0, 2);
    twig.set(1, 7);
    twig.set(3, 8);
    twig.query_prod(4, 5);
    twig.query_prod(4, 1);
    twig.query_prod(4, 0);
    CHECK(twig.solve() == std::vector<I>({19, 20, 24}));
    // 辺交換なしで長い列を繰り返し照会し、直接探索の上限を超える。
    constexpr int n = 8192;
    std::vector<std::pair<int, int>> edges;
    for (int v = 1; v < n; ++v) edges.emplace_back(v-1, v);
    Sum path(std::vector<I>(n, 1), edges);
    for (int i = 0; i < 128; ++i) path.query_prod(0, n-1);
    CHECK(path.solve() == std::vector<I>(128, n));
    OfflineDynamicForestSum<I> sparse(std::vector<I>(n, 1));
    sparse.add(0, 5);
    sparse.query_sum(0);
    for (auto [u, v] : edges) sparse.link(u, v);
    sparse.query_sum(0);
    sparse.add(42, -5);
    sparse.query_sum(1);
    for (auto [u, v] : edges) sparse.cut(v, u);
    sparse.query_sum(42);
    CHECK(sparse.solve() == std::vector<I>({6, n+5, n, -4}));
}
