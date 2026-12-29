// verification-helper: PROBLEM https://judge.yosupo.jp/problem/dynamic_tree_vertex_add_subtree_sum
#include "../../../DataStructure/OfflineDynamicForestSum.hpp"
#include "../../../Others/FastIO.hpp"
#include <vector>

int main() {
    FastIO io;
    io.try_map_input();
    int n, q;
    io.read(n, q);
    std::vector<long long> a(n);
    io.read_n(a.data(), a.size());
    OfflineDynamicForestSum<long long> tree(std::move(a));
    tree.reserve(q);
    for (int i = 1; i < n; ++i) {
        int u, v;
        io.read(u, v);
        tree.link(u, v);
    }
    while (q--) {
        int t, u, v;
        io.read(t, u, v);
        if (t == 0) {
            int w, x;
            io.read(w, x);
            tree.cut(u, v);
            tree.link(w, x);
        } else if (t == 1) {
            tree.add(u, v);
        } else {
            tree.query_subtree_sum(v, u);
        }
    }
    for (auto x : tree.solve()) io.write(x);
}
