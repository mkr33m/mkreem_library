#include "../Graph/Tree.hpp"

#include <cassert>
#include <limits>
#include <numeric>
#include <random>
#include <sstream>

struct InputEdge {
    int u, v;
    long long weight;
};

using Matrix = std::vector<std::vector<long long>>;

// 小さい木の全点対距離を Floyd–Warshall で求める。
Matrix all_distances(int n, const std::vector<InputEdge>& edges, bool weighted) {
    constexpr long long inf = 1LL << 60;
    Matrix dist(n, std::vector<long long>(n, inf));
    for (int v = 0; v < n; ++v) {
        dist[v][v] = 0;
    }
    for (const auto& [u, v, weight] : edges) {
        dist[u][v] = dist[v][u] = weighted ? weight : 1;
    }
    for (int k = 0; k < n; ++k) {
        for (int i = 0; i < n; ++i) {
            for (int j = 0; j < n; ++j) {
                dist[i][j] = std::min(dist[i][j], dist[i][k] + dist[k][j]);
            }
        }
    }
    return dist;
}

std::vector<long long> eccentricities(const Matrix& dist) {
    std::vector<long long> result;
    for (const auto& row : dist) {
        result.push_back(*std::max_element(row.begin(), row.end()));
    }
    return result;
}

int farthest(const std::vector<long long>& row) {
    return static_cast<int>(std::max_element(row.begin(), row.end()) - row.begin());
}

void check_tree(int n, int root, const std::vector<InputEdge>& edges) {
    Tree<long long> tree(n, root), directed(n, root);
    auto hops = all_distances(n, edges, false);
    auto dist = all_distances(n, edges, true);
    std::vector<int> parent(n, -1), parent_id(n, -1), degree(n);
    std::vector<std::vector<int>> children(n);
    for (int id = 0; id < static_cast<int>(edges.size()); ++id) {
        auto [u, v, weight] = edges[id];
        tree.add_edge(u, v, weight);
        ++degree[u];
        ++degree[v];
        if (hops[root][v] < hops[root][u]) {
            std::swap(u, v);
        }
        parent[v] = u;
        parent_id[v] = id;
        children[u].push_back(v);
        directed.add_directed_edge(u, v, weight);
    }

    // 任意の根からの距離で求めた親を、根を含む形と省く形の両方で読み直す。
    std::vector<int> compact;
    for (int p : parent) if (p != -1) compact.push_back(p + 1);
    Tree<> full(n, root), short_form(n, root);
    full.read_parents(parent, 0, true);
    short_form.read_parents(compact);
    assert(full.get_order() == short_form.get_order());
    for (int v = 0; v < n; ++v) {
        assert(full.get_parent(v) == parent[v] && short_form.get_parent(v) == parent[v]);
        assert(full.get_degree(v) == static_cast<int>(children[v].size()));
        assert(short_form.get_degree(v) == degree[v]);
        assert(short_form.get_weighted_depth(v) == hops[root][v]);
        if (v != root) assert(short_form.get_parent_edge(v)->id == v - (v > root));
    }

    auto ecc = eccentricities(dist);
    long long length = *std::max_element(ecc.begin(), ecc.end());
    assert(tree.get_diameter_length() == length);
    assert(tree.get_eccentricities() == ecc);
    auto path = tree.get_tree_diameter(root);
    assert(!path.empty());
    assert(path.front() == farthest(dist[root]));
    assert(path.back() == farthest(dist[path.front()]));
    assert(static_cast<long long>(path.size()) == hops[path.front()][path.back()] + 1);
    long long path_length = 0;
    for (std::size_t i = 1; i < path.size(); ++i) {
        assert(hops[path[i - 1]][path[i]] == 1);
        path_length += dist[path[i - 1]][path[i]];
    }
    assert(path_length == length);

    auto hop_ecc = eccentricities(hops);
    long long radius = *std::min_element(hop_ecc.begin(), hop_ecc.end());
    std::vector<int> centers, centroids;
    for (int v = 0; v < n; ++v) {
        assert(tree.get_degree(v) == degree[v]);
        assert(directed.get_degree(v) == static_cast<int>(children[v].size()));
        if (hop_ecc[v] == radius) {
            centers.push_back(v);
        }
        // 隣接頂点ごとに、v を除いたあとの成分を数える。
        int largest = 0;
        for (int u = 0; u < n; ++u) {
            if (hops[v][u] == 1) {
                int component = 0;
                for (int w = 0; w < n; ++w) {
                    component += hops[u][w] < hops[v][w];
                }
                largest = std::max(largest, component);
            }
        }
        if (largest <= n / 2) {
            centroids.push_back(v);
        }
    }
    assert(tree.get_centers() == centers);

    tree.build();
    tree.build();
    directed.build();
    assert(tree.get_order() == directed.get_order());
    assert(tree.get_tree_diameter(root) == path);
    for (const auto* built : {&tree, &directed}) {
        assert(built->size() == n && built->get_root() == root);
        assert(built->get_centroids() == centroids);
        const auto& order = built->get_order();
        assert(static_cast<int>(order.size()) == n && order.front() == root);
        std::vector<int> sorted_order = order, vertices(n);
        std::sort(sorted_order.begin(), sorted_order.end());
        std::iota(vertices.begin(), vertices.end(), 0);
        assert(sorted_order == vertices);
        for (int v = 0; v < n; ++v) {
            assert(built->get_parent(v) == parent[v]);
            assert(built->get_depth(v) == hops[root][v]);
            assert(built->get_weighted_depth(v) == dist[root][v]);
            assert(built->get_children(v) == children[v]);
            auto edge = built->get_parent_edge(v);
            assert(edge.has_value() == (v != root));
            if (edge) {
                assert(edge->from == parent[v] && edge->to == v);
                assert(edge->id == parent_id[v] && edge->cost == edges[parent_id[v]].weight);
            }
            auto [l, r] = built->get_subtree_range(v);
            assert(0 <= l && l < r && r <= n && order[l] == v);
            assert(r - l == built->get_size(v));
            for (int i = 0; i < n; ++i) {
                int u = order[i];
                bool descendant = hops[root][v] + hops[v][u] == hops[root][u];
                assert(descendant == (l <= i && i < r));
            }
        }
    }
}

int main() {
    check_tree(1, 0, {});
    check_tree(3, 2, {{0, 1, 0}, {1, 2, 0}});
    check_tree(4, 2, {{0, 1, 1}, {1, 2, 1}, {2, 3, 1}});
    // 辺数で測った中心は重心と異なり、重みの影響も受けない。
    check_tree(7, 4, {{0, 1, 2}, {0, 2, 1}, {0, 3, 1}, {0, 4, 0}, {4, 5, 7}, {5, 6, 0}});
    check_tree(3, 1, {{0, 1, 3'000'000'000LL}, {1, 2, 3'000'000'000LL}});
    Tree<int> limit(4);
    const int max = std::numeric_limits<int>::max();
    limit.add_edge(0, 1, max - 1);
    limit.add_edge(1, 2, 1);
    limit.add_edge(2, 3, 0);
    assert((limit.get_tree_diameter() == std::vector<int>{2, 1, 0}));
    assert(limit.get_diameter_length() == max);
    assert((limit.get_eccentricities() == std::vector<int>{max, max - 1, max, max}));

    // read() は入力のオフセットを適用し、負辺を含む外向き木も構築できる。
    std::istringstream input("3 1 -5\n3 2 8\n2 4 -2\n");
    auto* original = std::cin.rdbuf(input.rdbuf());
    Tree<int> read_tree(4, 2);
    read_tree.read(true, true);
    std::cin.rdbuf(original);
    assert((read_tree.get_order() == std::vector<int>{2, 0, 1, 3}));
    assert(read_tree.get_parent(3) == 1 && read_tree.get_weighted_depth(3) == 6);
    assert(read_tree.get_parent_edge(0)->cost == -5);
    assert((read_tree.get_subtree_range(1) == std::pair<int, int>{2, 4}));

    // 単頂点、通常の 1 始まり、根 2 を飛ばす入力を連続して読み、後続のクエリを残す。
    std::istringstream parents("1 1 2 2\n3 1 3\n42");
    original = std::cin.rdbuf(parents.rdbuf());
    Tree<> single(1), t(5), parsed(4, 2);
    single.read_parents();
    t.read_parents();
    parsed.read_parents();
    int next = -1;
    std::cin >> next;
    std::cin.rdbuf(original);
    assert(single.get_size(0) == 1 && next == 42);
    assert(t.get_parent(4) == 1 && t.get_size(1) == 3);
    assert((parsed.get_order() == std::vector<int>{2, 0, 1, 3}));
    assert(parsed.get_size(0) == 2 && parsed.get_diameter_length() == 3);

    std::mt19937 rng(20261203);
    for (int trial = 0; trial < 500; ++trial) {
        int n = 1 + rng() % 22;
        std::vector<int> labels(n);
        std::iota(labels.begin(), labels.end(), 0);
        std::shuffle(labels.begin(), labels.end(), rng);
        std::vector<InputEdge> edges;
        for (int i = 1; i < n; ++i) {
            int u = labels[i], v = labels[rng() % i];
            if (rng() % 2) {
                std::swap(u, v);
            }
            edges.push_back({u, v, static_cast<long long>(rng() % 9)});
        }
        std::shuffle(edges.begin(), edges.end(), rng);
        check_tree(n, rng() % n, edges);
    }

    constexpr int n = 200'000;
    Tree<int> chain(n, n - 1);
    for (int v = 1; v < n; ++v) {
        chain.add_edge(v - 1, v);
    }
    assert(static_cast<int>(chain.get_tree_diameter().size()) == n);
    assert(chain.get_diameter_length() == n - 1);
    assert((chain.get_centers() == std::vector<int>{n / 2 - 1, n / 2}));
    auto ecc = chain.get_eccentricities();
    assert(ecc.front() == n - 1 && ecc[n / 2] == n / 2);
    chain.build();
    assert((chain.get_subtree_range(n / 2) == std::pair<int, int>{n / 2 - 1, n}));
    assert(chain.get_order().back() == 0);
}
