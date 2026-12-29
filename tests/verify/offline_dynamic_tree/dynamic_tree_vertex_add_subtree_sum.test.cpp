// verification-helper: PROBLEM https://judge.yosupo.jp/problem/dynamic_tree_vertex_add_subtree_sum
#include "../../../DataStructure/OfflineDynamicForestSum.hpp"
#include "io.hpp"
#include <vector>

int main() {
    FastIO io;
    io.try_map_input();
    int n, q;
    io.read(n, q);
    TreeInput input(io, n + 2 * (n - 1) + 3 * q);
    std::vector<long long> a(n);
    for (auto& x : a) x = input.next();
    OfflineDynamicForestSum<long long> tree(std::move(a));
    tree.reserve(q);
    for (int i = 1; i < n; ++i) {
        int u = input.next(), v = input.next();
        tree.link(u, v);
    }
    while (q--) {
        int t = input.next(), u = input.next(), v = input.next();
        if (t == 0) {
            input.extend(2);
            int w = input.next(), x = input.next();
            tree.cut(u, v);
            tree.link(w, x);
        } else if (t == 1) {
            tree.add(u, v);
        } else {
            tree.query_subtree_sum(v, u);
        }
    }
    auto ans = tree.solve();
    if (!ans.empty()) io.write_range(ans, '\n');
}
