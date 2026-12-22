#include "../DataStructure/GraphUnionFind.hpp"
#include "../DataStructure/UnionFindWithData.hpp"
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <numeric>
#include <random>
#include <stdexcept>
#include <utility>
#include <vector>

namespace {
void check_at(int line, bool ok) {
    if (!ok) {
        std::cerr << "UnionFind component test failed at line " << line << '\n';
        std::abort();
    }
}
#define check(...) check_at(__LINE__, (__VA_ARGS__))

struct Sum {
    using S = long long;
    static S e() { return 0; }
    static S op(S a, S b) { return a + b; }
};

struct Min {
    using S = int;
    static S e() { return 1000000000; }
    static S op(S a, S b) { return std::min(a, b); }
};

void boundaries() {
    UnionFindWithData<Min> data;
    GraphUnionFind graph;
    check(data.connected() && data.groups().empty());
    check(graph.is_forest() && graph.cycle_rank() == 0 && graph.tree_component_count() == 0);
    data.reset(2);
    check(data.component_data(1) == Min::e());
    data.reset(std::vector<int>{7, 3, 8});
    check(data.merge(1, 0) == 1 && data.component_data(0) == 3);
    data.set_component_data(0, 10);
    data.apply(1, 9);
    check(data.component_data(0) == 9 && data.merge(2, 0) == 1 && data.component_data(1) == 8);
    graph.reset(4);
    check(!graph.add_edge(0, 0) && graph.is_unicyclic(0));
    check(graph.add_edge(2, 3) && graph.is_tree(3));
    check(!graph.add_edge(3, 2) && graph.is_unicyclic(3));
    check(graph.add_edge(0, 3) && graph.tree_component_count() == 1);
    check(graph.cycle_rank(2) == 2 && graph.edge_count(0) == 4 && graph.is_tree(1));
    try { graph.reset(-1); check(false); } catch (const std::length_error&) {}
    try { data.reset(-1); check(false); } catch (const std::length_error&) {}
    check(graph.edge_count() == 4 && data.component_data(0) == 8);
    graph.reset();
    check(graph.edge_count() == 0 && graph.tree_component_count() == 4 && graph.is_forest());
}

void check_data(int n, std::mt19937& rng) {
    std::vector<int> id(n);
    std::iota(id.begin(), id.end(), 0);
    std::vector<long long> value(n);
    for (auto& x : value) x = int(rng() % 101) - 50;
    UnionFindWithData<Sum> uf(value);
    for (int step = 0; step < 8 * n; ++step) {
        int u = int(rng() % n), v = int(rng() % n), kind = int(rng() % 5);
        if (kind < 3) {
            int a = id[u], b = id[v];
            if (std::count(id.begin(), id.end(), a) < std::count(id.begin(), id.end(), b))
                std::swap(a, b);
            if (kind == 0) check(uf.merge(u, v) == a);
            if (kind == 1) check(uf.unite(u, v) == (a != b));
            if (kind == 2) check(uf.merge_info(u, v) == std::make_pair(a, a == b ? -1 : b));
            if (a != b) {
                value[a] += value[b];
                std::replace(id.begin(), id.end(), b, a);
            }
        } else {
            long long x = int(rng() % 201) - 100;
            if (kind == 3) {
                uf.apply(u, x);
                value[id[u]] += x;
            } else {
                uf.set_component_data(u, x);
                value[id[u]] = x;
            }
        }
        for (int i = 0; i < n; ++i)
            check(uf.leader(i) == id[i] && uf.component_data(i) == value[id[i]]);
    }
}

// 隣接リストから毎回探索し直し、次数の和から成分の辺数を求める。
void check_graph(int n, std::mt19937& rng) {
    GraphUnionFind graph(n);
    std::vector<std::vector<int>> adj(n);
    int last_count = n;
    for (int m = 1; m <= 3 * n; ++m) {
        int u = int(rng() % n), v = int(rng() % n);
        adj[u].push_back(v);
        adj[v].push_back(u);
        bool joined = graph.add_edge(u, v);
        std::vector<bool> seen(n);
        int count = 0, trees = 0;
        for (int i = 0; i < n; ++i) {
            if (seen[i]) continue;
            ++count;
            std::vector<int> group{i};
            seen[i] = true;
            int degree = 0;
            for (int j = 0; j < int(group.size()); ++j) {
                int a = group[j];
                degree += int(adj[a].size());
                for (int b : adj[a]) if (!seen[b]) {
                    group.push_back(b);
                    seen[b] = true;
                }
            }
            int rank = degree / 2 - int(group.size()) + 1;
            trees += rank == 0;
            for (int a : group) {
                check(graph.same(i, a) && graph.size(a) == int(group.size()));
                check(graph.edge_count(a) == degree / 2 && graph.cycle_rank(a) == rank);
                check(graph.is_tree(a) == (rank == 0) && graph.is_unicyclic(a) == (rank == 1));
            }
        }
        check(joined == (count < last_count) && graph.component_count() == count);
        check(graph.edge_count() == m && graph.cycle_rank() == m - n + count);
        check(graph.tree_component_count() == trees && graph.is_forest() == (trees == count));
        last_count = count;
    }
}
} // namespace

int main() {
    boundaries();
    std::mt19937 rng(20261222);
    for (int t = 0; t < 200; ++t) {
        check_data(t % 40 + 1, rng);
        check_graph(t % 40 + 1, rng);
    }
}
