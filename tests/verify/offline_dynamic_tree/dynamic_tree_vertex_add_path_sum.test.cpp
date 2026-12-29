// verification-helper: PROBLEM https://judge.yosupo.jp/problem/dynamic_tree_vertex_add_path_sum
#include "../../../DataStructure/OfflineDynamicTreePath.hpp"
#include "../offline_dynamic_tree/io.hpp"
#include <vector>

int main() {
    FastIO io;
    io.try_map_input();
    int n, q;
    io.read(n, q);
    TreeInput input(io, n + 2 * (n - 1) + 3 * q);
    std::vector<long long> a(n);
    for (auto& x : a) x = input.next();
    std::vector<std::pair<int, int>> edges(n - 1);
    for (auto& [u, v] : edges) { u = input.next(); v = input.next(); }
    OfflineDynamicTreePath<long long, monoid::Sum<long long>::op, monoid::Sum<long long>::e, true> tree(a, std::move(edges));
    tree.reserve(q);
    while (q--) {
        int t = input.next(), u = input.next(), v = input.next();
        if (t == 0) {
            input.extend(2);
            int w = input.next(), x = input.next();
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
