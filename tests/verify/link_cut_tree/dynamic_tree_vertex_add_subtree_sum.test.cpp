// verification-helper: PROBLEM https://judge.yosupo.jp/problem/dynamic_tree_vertex_add_subtree_sum
#include "../../../DataStructure/LinkCutTree.hpp"
#include "../../../Others/FastIO.hpp"
#include <vector>

long long add(long long x, long long y) { return x + y; }
long long zero() { return 0; }
long long neg(long long x) { return -x; }

int main() {
    FastIO io;
    io.try_map_input();
    int n, q;
    io.read(n, q);
    std::vector<long long> a(n);
    io.read_n(a.data(), a.size());
    std::vector<std::pair<int, int>> edges(n - 1);
    for (auto& [u, v] : edges) io.read(u, v);
    LinkCutTreeGroup<long long, add, zero, neg> tree(a, edges);
    while (q--) {
        int t, u, v;
        io.read(t, u, v);
        if (t == 0) {
            int w, x;
            io.read(w, x);
            tree.cut(u, v);
            tree.link_unchecked(w, x);
        } else if (t == 1) {
            a[u] += v;
            tree.set(u, a[u]);
        } else {
            io.write(tree.edge_side_prod(v, u));
        }
    }
}
