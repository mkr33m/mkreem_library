// verification-helper: PROBLEM https://judge.yosupo.jp/problem/dynamic_tree_vertex_add_path_sum
#include "../../../DataStructure/OfflineDynamicTreePath.hpp"
#include "../../../Others/FastIO.hpp"
#include <vector>

int main() {
    FastIO io;
    io.try_map_input();
    int n, q;
    io.read(n, q);
    std::vector<long long> a(n);
    io.read_n(a.data(), a.size());
    std::vector<std::pair<int, int>> edges(n - 1);
    for (auto& [u, v] : edges) io.read(u, v);
    OfflineDynamicTreePath<long long, monoid::Sum<long long>::op, monoid::Sum<long long>::e, true> tree(a, std::move(edges));
    tree.reserve(q);
    while (q--) {
        int t, u, v;
        io.read(t, u, v);
        if (t == 0) {
            int w, x;
            io.read(w, x);
            tree.relink(u, v, w, x);
        } else if (t == 1) {
            a[u] += v;
            tree.set(u, a[u]);
        } else {
            tree.query_prod(u, v);
        }
    }
    for (auto x : tree.solve()) io.write(x);
}
