#include <algorithm>
#include <cassert>
#include <iostream>
#include <numeric>
#include <random>
#include <utility>
#include <vector>
#include "../Graph/LCA.hpp"

bool contains(const std::vector<int>& path, int v) {
    return std::find(path.begin(), path.end(), v) != path.end();
}

int check_tree(int root, const std::vector<std::pair<int, int>>& edges,
               std::mt19937& rng, bool exhaustive) {
    int n = static_cast<int>(edges.size()) + 1;
    Tree<long long> tree(n, root);
    std::vector<std::vector<int>> adj(n);
    for (auto [u, v] : edges) {
        tree.add_edge(u, v, static_cast<long long>(u) - v);
        adj[u].push_back(v);
        adj[v].push_back(u);
    }
    tree.build();
    LCA lca(tree);
    const StaticLCA index(tree);

    // Recover paths independently by searching from each possible start vertex.
    std::vector<std::vector<std::vector<int>>> paths(n, std::vector<std::vector<int>>(n));
    for (int start = 0; start < n; start++) {
        paths[start][start] = {start};
        std::vector<int> queue{start};
        for (std::size_t i = 0; i < queue.size(); i++) {
            int v = queue[i];
            for (int to : adj[v]) {
                if (paths[start][to].empty()) {
                    paths[start][to] = paths[start][v];
                    paths[start][to].push_back(to);
                    queue.push_back(to);
                }
            }
        }
    }

    auto check_query = [&](int u, int v, int x, int y) {
        const auto& uv = paths[u][v];
        const auto& xy = paths[x][y];
        assert(lca.get_path(u, v) == uv);

        const auto& xu = paths[x][u];
        const auto& xv = paths[x][v];
        auto prefix_end = std::mismatch(xu.begin(), xu.end(), xv.begin(), xv.end()).first;
        assert(lca.lca(u, v, x) == *(prefix_end - 1));

        int median = -1;
        int first = -1, last = -1;
        for (int p : uv) {
            if (contains(xu, p) && contains(xv, p)) {
                assert(median == -1);
                median = p;
            }
            if (contains(xy, p)) {
                if (first == -1) {
                    first = p;
                }
                last = p;
            }
        }
        assert(lca.median(u, v, x) == median);
        assert(lca.path_intersection(u, v, x, y) == std::make_pair(first, last));

        int subtree_size = 0;
        for (const auto& path : paths[x]) {
            subtree_size += contains(path, u);
        }
        assert(lca.get_subtree_size(u, x) == subtree_size);

        const auto& root_u = paths[root][u];
        const auto& root_v = paths[root][v];
        prefix_end = std::mismatch(root_u.begin(), root_u.end(), root_v.begin(), root_v.end()).first;
        assert(lca.lca(u, v) == *(prefix_end - 1));
        assert(index.lca(u, v) == *(prefix_end - 1));
    };

    if (exhaustive) {
        for (int u = 0; u < n; u++) {
            for (int v = 0; v < n; v++) {
                for (int x = 0; x < n; x++) {
                    for (int y = 0; y < n; y++) {
                        check_query(u, v, x, y);
                    }
                }
            }
        }
        return n * n * n * n;
    }

    constexpr int queries = 320;
    std::uniform_int_distribution<int> vertex(0, n - 1);
    for (int i = 0; i < queries; i++) {
        int u = vertex(rng), v = vertex(rng), x = vertex(rng), y = vertex(rng);
        check_query(u, v, x, y);
    }
    return queries;
}

void check_static_lca_labels(bool permute) {
    std::mt19937 rng(801546);
    // Test both RMQ encodings around block boundaries (n - 1 entries).
    for (int n : {2, 3, 9, 10, 64, 65, 66, 128, 129, 130, 194, 257}) {
        std::vector<int> label(n), parent(n, -1), depth(n);
        std::iota(label.begin(), label.end(), 0);
        if (permute) std::shuffle(label.begin(), label.end(), rng);
        Tree<> tree(n, label[0]);
        for (int i = 1; i < n; ++i) {
            int p = label[rng() % i], v = label[i];
            parent[v] = p;
            depth[v] = depth[p] + 1;
            tree.add_directed_edge(p, v);
        }
        tree.build();
        const StaticLCA<int> index(tree);
        for (int u = 0; u < n; ++u) {
            for (int v = 0; v < n; ++v) {
                int a = u, b = v;
                while (depth[a] > depth[b]) a = parent[a];
                while (depth[b] > depth[a]) b = parent[b];
                while (a != b) {
                    a = parent[a];
                    b = parent[b];
                }
                assert(index.lca(u, v) == a);
            }
        }
    }
}

void check_static_lca() {
    check_static_lca_labels(false);
    check_static_lca_labels(true);

    // A single decreasing edge invalidates vertex minima even with root 0.
    Tree<> tree(6);
    tree.add_directed_edge(0, 1);
    tree.add_directed_edge(0, 4);
    tree.add_directed_edge(4, 2);
    tree.add_directed_edge(2, 3);
    tree.add_directed_edge(2, 5);
    tree.build();
    const StaticLCA fallback(tree);
    assert(fallback.lca(4, 3) == 4);
    assert(fallback.lca(5, 4) == 4);

    constexpr int n = 200000;
    for (int root : {n - 1, n / 2}) {
        Tree<> path(n, root);
        for (int i = 1; i < n; ++i) path.add_edge(i, i - 1);
        path.build();
        const StaticLCA index(path);
        for (int i = 0; i < n; ++i) {
            int j = n - 1 - i;
            assert(index.lca(i, j) == std::clamp(root, std::min(i, j), std::max(i, j)));
            assert(index.lca(i, 0) == std::min(root, i));
        }
    }
    Tree<> star(n, n - 1);
    for (int i = 0; i < n - 1; ++i) star.add_directed_edge(n - 1, i);
    star.build();
    const StaticLCA index(star);
    for (int i = 0; i < n; ++i) {
        assert(index.lca(i, i) == i);
        assert(index.lca(i, (i + 1) % n) == n - 1);
    }
}

int main() {
    check_static_lca();
    std::mt19937 rng(948032);
    int exhaustive_queries = 0;
    exhaustive_queries += check_tree(0, {}, rng, true);
    exhaustive_queries += check_tree(2, {{0, 1}, {1, 2}, {2, 3}, {3, 4}, {4, 5}}, rng, true);
    exhaustive_queries += check_tree(4, {{0, 1}, {0, 2}, {0, 3}, {0, 4}, {0, 5}}, rng, true);
    exhaustive_queries += check_tree(3, {{3, 6}, {3, 0}, {6, 2}, {6, 1}, {0, 5}, {0, 4}}, rng, true);
    exhaustive_queries += check_tree(6, {{0, 1}, {1, 2}, {1, 3}, {3, 4}, {3, 5}, {5, 6}, {5, 7}}, rng, true);

    int random_queries = 0;
    constexpr int random_trees = 300;
    std::uniform_int_distribution<int> size(1, 50);
    for (int i = 0; i < random_trees; i++) {
        int n = size(rng);
        std::vector<std::pair<int, int>> edges;
        for (int v = 1; v < n; v++) {
            std::uniform_int_distribution<int> parent(0, v - 1);
            edges.emplace_back(parent(rng), v);
        }
        std::uniform_int_distribution<int> root(0, n - 1);
        random_queries += check_tree(root(rng), edges, rng, false);
    }
    std::cout << exhaustive_queries << " exhaustive queries and " << random_queries
              << " random queries passed.\n";
}
