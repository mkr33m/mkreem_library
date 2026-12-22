#include "../DataStructure/UnionFind.hpp"
#include "../DataStructure/UF_ComponentSum.hpp"
#include <algorithm>
#include <climits>
#include <cstdlib>
#include <iostream>
#include <numeric>
#include <random>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

namespace {
using V = std::vector<int>;
using Values = std::vector<long long>;

void check_at(int line, bool ok) {
    if (!ok) {
        std::cerr << "UnionFind regression failed at line " << line << '\n';
        std::abort();
    }
}
#define check(...) check_at(__LINE__, (__VA_ARGS__))

void callbacks() {
    Values total{1, 2, 4, 8, 16};
    std::vector<std::pair<int, int>> calls;
    UnionFind* view = nullptr;
    auto op = [&](int keep, int absorbed) {
        check(view->root(absorbed) == keep && view->is_root(keep));
        calls.emplace_back(keep, absorbed);
        total[keep] += total[absorbed];
    };
    UF_ComponentSum uf(5, op);
    static_assert(std::is_same_v<decltype(uf), UF_ComponentSum<decltype(op)>>);
    static_assert(std::is_same_v<decltype(uf.merge(0, 1)), bool>);
    view = &uf;
    check(uf.merge(3, 0) && uf.unite(2, 1));
    check(!uf.merge(0, 3) && !uf.unite(2, 2));
    auto [r, s] = uf.merge_info(1, 0);
    check(r == 2 && s == 3);
    auto [x, y] = uf.merge_info(3, 2);
    check(x == 2 && y == -1);
    check(uf.groups() == std::vector<V>({{0, 1, 2, 3}, {4}}));
    check(uf.merge(4, 0) && total[uf.root(3)] == 31);
    check(uf.add_vertex() == 5 && uf.roots() == V({2, 5}));
    check(calls == std::vector<std::pair<int, int>>({{3, 0}, {2, 1}, {2, 3}, {2, 4}}));
}

void boundaries() {
    UnionFind empty;
    static_assert(std::is_same_v<decltype(empty.merge(0, 1)), int>);
    check(empty.connected() && empty.component_count() == 0 && empty.groups().empty());
    check(empty.add_vertex() == 0 && empty.add_vertex() == 1 && empty.unite(1, 0));
    empty.reset();
    check(empty.roots() == V({0, 1}) && !empty.connected());
    empty.reset(3);
    check(empty.groups() == std::vector<V>({{0}, {1}, {2}}));
    try {
        empty.reset(-1);
        check(false);
    } catch (const std::length_error&) {}
    check(empty.vertex_count() == 3 && empty.component_count() == 3 && empty.size(2) == 1);
    empty.reset(0);
    check(empty.roots().empty() && empty.component_ids().empty());
    UF_ComponentSum none(Values{});
    check(none.connected() && none.sums().empty() && none.vertex_count() == 0);
    check(none.add_vertex() == 0 && none.add_vertex(42) == 1);
    check(none.value(0) == 0 && none.merge(1, 0) && none[0] == 42);

    // 同サイズ同士を併合し、深い経路を残した状態で調べる。
    constexpr int n = 1 << 16;
    UF_ComponentSum<long long> uf(n, 1LL << 36);
    for (int width = 1; width < n; width *= 2) {
        for (int i = 0; i < n; i += width * 2) check(uf.merge(i, i + width));
    }
    check(uf.sum(n - 1) == (1LL << 52) && uf.size(n - 1) == n);
    check(uf.roots() == V{0} && uf.connected());
    for (int v = n - 1; v >= 0; --v) check(uf.root(v) == 0);
}

void values_and_operations() {
    UF_ComponentSum single({5});
    UF_ComponentSum pair({1, 2});
    auto list = {INT_MAX, INT_MAX};
    UF_ComponentSum from_list(list);
    check(from_list.merge(0, 1) && from_list[0] == 2LL * INT_MAX);
    V v{3, 4, 5};
    UF_ComponentSum braced{v};
    UF_ComponentSum braced_list{list};
    check(braced.vertex_count() == 3 && braced[2] == 5);
    check(braced_list.vertex_count() == 2 && braced_list[1] == INT_MAX);
    check(single.vertex_count() == 1 && single[0] == 5);
    check(pair.vertex_count() == 2 && pair[1] == 2);
    UF_ComponentSum weights{5, 8, 1};
    check(weights.merge(0, 1));
    int count = 0;
    auto record = [&](long long a, long long b) {
        check(a == 13 && b == 1);
        ++count;
    };
    check(weights.merge_with(2, 1, record));
    check(!weights.merge_with(2, 0, record));
    check(count == 1 && weights.sum(1) == 14);
    weights.set(1, -7);
    weights.reset();
    check(weights.sums() == Values({5, -7, 1}) && !weights.same(0, 1));

    UF_ComponentSum zero(2);
    zero.add(1, 2LL * INT_MAX);
    check(zero.sum(0) == 0 && zero.sum(1) == 2LL * INT_MAX);
    UF_ComponentSum fill(2, INT_MAX);
    UF_ComponentSum promoted(V{INT_MAX, INT_MAX});
    check(fill.merge(0, 1) && promoted.merge(0, 1));
    check(fill.sum(0) == 2LL * INT_MAX && promoted.sum(1) == 2LL * INT_MAX);

    // 更新前後の値は表現できるが、差分や他の頂点の和は long long に収まらない。
    UF_ComponentSum extremes(Values{LLONG_MIN, LLONG_MAX, 1});
    extremes.set(0, LLONG_MAX);
    check(extremes.sum(0) == LLONG_MAX);
    extremes.set(0, -1);
    extremes.merge(0, 1);
    extremes.merge(0, 2);
    extremes.set(0, -2);
    check(extremes[2] == LLONG_MAX - 1 && extremes.value(0) == -2);

    UF_ComponentSum mn(V{8, 3, 5}, [](int x, int y) { return std::min(x, y); });
    mn.merge(2, 0);
    check(mn.get(0) == 5);
    mn.apply(0, 4);
    mn.apply(2, 9);
    check(mn.value(2) == 5 && mn.sums() == V({3, 4}));
    auto xor_op = [](int x, int y) { return x ^ y; };
    UF_ComponentSum bits(V{1, 2, 3}, xor_op, xor_op);
    bits.merge(1, 2);
    bits.set(2, 8);
    bits.apply(1, 4);
    check(bits.value(1) == 6 && bits.get(2) == 14);
}

void random_test(std::mt19937& rng, int n) {
    Values a(n);
    for (auto& x : a) x = int(rng() % 101) - 50;
    UF_ComponentSum sums(a);
    UnionFind uf(n);
    V id(n);
    std::iota(id.begin(), id.end(), 0);
    for (int step = 0; step < 12 * n; ++step) {
        int u = rng() % n, v = rng() % n;
        int kind = rng() % 6;
        if (kind < 3) {
            int keep = id[u], drop = id[v];
            if (std::count(id.begin(), id.end(), keep) < std::count(id.begin(), id.end(), drop))
                std::swap(keep, drop);
            bool changed = keep != drop;
            if (kind == 0) {
                check(uf.merge(u, v) == keep && sums.merge(u, v) == changed);
            } else if (kind == 1) {
                check(uf.unite(u, v) == changed && sums.unite(u, v) == changed);
            } else {
                auto [r, s] = uf.merge_info(u, v);
                auto [x, y] = sums.merge_info(u, v);
                check(r == keep && s == (changed ? drop : -1) && x == r && y == s);
            }
            std::replace(id.begin(), id.end(), drop, keep);
        } else if (kind == 3) {
            long long delta = int(rng() % 201) - 100;
            sums.add(u, delta);
            a[u] += delta;
        } else if (kind == 4) {
            a[u] = int(rng() % 201) - 100;
            sums.set(u, a[u]);
        } else {
            check(uf.same(u, v) == (id[u] == id[v]) && sums.same(u, v) == (id[u] == id[v]));
        }

        Values total(n);
        V size(n), roots;
        for (int i = 0; i < n; ++i) {
            total[id[i]] += a[i];
            ++size[id[i]];
            if (id[i] == i) roots.push_back(i);
        }
        for (int i = 0; i < n; ++i) {
            check(uf.root(i) == id[i] && sums.leader(i) == id[i]);
            check(uf.is_root(i) == (id[i] == i) && uf.size(i) == size[id[i]]);
            check(sums.value(i) == a[i] && sums.sum(i) == total[id[i]]);
            check(sums.get(i) == total[id[i]] && sums[i] == total[id[i]]);
        }
        check(uf.vertex_count() == n && sums.vertex_count() == n);
        check(uf.connected() == (roots.size() == 1) && sums.connected() == uf.connected());
        check(uf.component_count() == int(roots.size()) && sums.component_count() == uf.component_count());
        check(uf.roots() == roots && sums.roots() == roots);
        if (step % 8 == 0) {
            std::vector<V> groups;
            V ids(n);
            Values expected;
            for (int r : roots) {
                groups.emplace_back();
                expected.push_back(total[r]);
                for (int i = 0; i < n; ++i) if (id[i] == r) {
                    groups.back().push_back(i);
                    ids[i] = int(groups.size()) - 1;
                }
            }
            check(uf.groups() == groups && sums.groups() == groups);
            check(uf.component_ids() == ids && sums.component_ids() == ids);
            check(sums.sums() == expected);
        }
    }
}
} // namespace

int main() {
    callbacks();
    boundaries();
    values_and_operations();
    std::mt19937 rng(20261222);
    for (int t = 0; t < 200; ++t) random_test(rng, t % 40 + 1);
    std::cout << "UnionFind tests passed\n";
}
