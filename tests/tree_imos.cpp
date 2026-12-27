#include "../Graph/TreeImos.hpp"
#include <algorithm>
#include <cassert>
#include <limits>
#include <numeric>
#include <random>
#include <type_traits>
#include <utility>
#include <vector>

namespace {
using ll = long long;
static_assert(!std::is_constructible_v<TreeImos<>, Tree<>&&>);
static_assert(!std::is_constructible_v<TreeImos<>, const Tree<>&&>);

// 乗算・除算や整数への変換を持たない加法群。
struct Value {
    int x = 0;
    Value& operator+=(Value y) { x += y.x; return *this; }
    Value& operator-=(Value y) { x -= y.x; return *this; }
    bool operator==(Value y) const { return x == y.x; }
};

template<class T, class W>
void check(const TreeImos<T, W>& imos, const std::vector<T>& vertices, const std::vector<T>& edges) {
    assert(imos.size() == int(vertices.size()));
    assert(imos.edge_values() == edges);
    assert(imos.vertex_values() == vertices);
    auto both = imos.build();
    assert(both.first == vertices && both.second == edges);
}

template<class T>
void check_limits(const Tree<>& tree) {
    // 倍や符号反転が表現範囲を超える場合にも、結果はすべて T に収まる。
    TreeImos<T> imos(tree);
    T lo = std::numeric_limits<T>::lowest(), hi = std::numeric_limits<T>::max();
    imos.add_path(0, 2, lo);
    imos.add_path(3, 4, hi);
    check(imos, {lo, lo, lo, hi, hi}, {lo, hi, lo, 0});
    imos.clear();
    imos.add_path(0, 2, hi);
    imos.add_path(3, 4, lo);
    check(imos, {hi, hi, hi, lo, lo}, {hi, lo, hi, 0});
}

void check_examples() {
    Tree<> tree(5, 3);
    tree.add_edge(1, 2);
    tree.add_edge(3, 4);
    tree.add_edge(0, 1);
    tree.add_edge(1, 3);
    tree.build();
    TreeImos<> imos(tree);
    imos.add_path(2, 4);
    imos.add_path(0, 2, -2);
    imos.add_path(3, 3, 5);
    check(imos, {-2, -1, -1, 6, 1}, {-1, 1, -2, 1});
    imos.clear();
    imos.add_walk({});
    imos.add_walk({2});
    imos.add_walk({0, 2, 2, 1, 4});
    check(imos, {1, 3, 3, 1, 1}, {2, 1, 1, 1});
    imos.add_walk({4, 0}, -2);
    imos.add_path_with_lca(4, 3, 3);
    check(imos, {-1, 1, 3, 0, 0}, {2, 0, -1, -1});
    TreeImos<Value> custom(tree);
    custom.add_path(0, 4, Value{3});
    custom.add_path(1, 2, Value{-7});
    check(custom, {{3}, {-4}, {-7}, {3}, {3}}, {{-7}, {3}, {3}, {3}});
    check_limits<signed char>(tree);
    check_limits<int>(tree);
    check_limits<ll>(tree);
    check_limits<unsigned long long>(tree);
#ifdef __SIZEOF_INT128__
    check_limits<__int128>(tree);
#endif
}

void check_random(int n, bool directed, std::mt19937& rng) {
    std::vector<int> labels(n), parent(n, -1), depth(n), id(n);
    std::iota(labels.begin(), labels.end(), 0);
    std::shuffle(labels.begin(), labels.end(), rng);
    Tree<ll> tree(n, labels[0]);
    for (int i = 1; i < n; ++i) {
        int v = labels[i], p = labels[rng() % i];
        parent[v] = p;
        depth[v] = depth[p] + 1;
    }
    std::shuffle(labels.begin() + 1, labels.end(), rng);
    for (int i = 1; i < n; ++i) {
        int v = labels[i], p = parent[v];
        id[v] = i - 1;
        ll cost = (int(rng() % 17) - 8) * 10000000000LL;
        if (directed) tree.add_directed_edge(p, v, cost);
        else if (rng() % 2) tree.add_edge(v, p, cost);
        else tree.add_edge(p, v, cost);
    }
    tree.build();
    TreeImos imos(tree);
    static_assert(std::is_same_v<decltype(imos), TreeImos<ll, ll>>);
    for (int round = 0; round < 2; ++round) {
        std::vector<ll> vertices(n), edges(n - 1), by_child(n);
        check(imos, vertices, edges);
        assert(imos.edge_values_by_child() == by_child);
        for (int q = 0; q < 256; ++q) {
            int a = rng() % n, b = rng() % n;
            ll x = (int(rng() % 31) - 15) * 1000000000LL;
            // 生成時の親と辺番号だけを使い、深い側から実際に 1 辺ずつたどる。
            int u = a, v = b;
            while (u != v) {
                if (depth[u] < depth[v]) std::swap(u, v);
                vertices[u] += x;
                edges[id[u]] += x;
                by_child[u] += x;
                u = parent[u];
            }
            vertices[u] += x;
            if (q % 2 == 0) imos.add_path(a, b, x);
            else imos.add_path_with_lca(a, b, u, x);
            if (q % 31 == 0 || q == 255) {
                check(imos, vertices, edges);
                assert(imos.edge_values_by_child() == by_child);
            }
        }
        imos.clear();
    }
}

void check_chain() {
    // 深さが頂点番号に等しくても、辺 ID 順とは限らない。
    Tree<> path(5);
    for (int v : {3, 1, 4, 2}) path.add_edge(v, v - 1);
    path.build();
    TreeImos<> line(path);
    line.add_walk({4, 1, 1, 3});
    line.add_path_with_lca(2, 0, 0, -2);
    line.add_path(4, 4, 3);
    check(line, {-2, 1, 0, 2, 4}, {2, -2, 1, 0});
    assert(line.edge_values_by_child() == std::vector<ll>({0, -2, 0, 2, 1}));

    constexpr int n = 150000;
    Tree<> tree(n, n - 1);
    for (int v = 0; v < n - 1; ++v) tree.add_directed_edge(v + 1, v);
    tree.build();
    TreeImos<> imos(tree);
    for (int v = 0; v < n; ++v) imos.add_path(0, v);
    auto [vertices, edges] = imos.build();
    for (int v = 0; v < n; ++v) assert(vertices[v] == n - v);
    for (int i = 0; i < n - 1; ++i) assert(edges[i] == n - i - 1);
}
} // namespace

int main() {
    check_examples();
    std::mt19937 rng(30971);
    for (int n : {1, 2, 3, 6, 13, 64, 65, 66, 130, 257}) {
        for (int i = 0; i < 12; ++i) check_random(n, i % 2, rng);
    }
    check_chain();
}
