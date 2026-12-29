// verification-helper: PROBLEM https://judge.yosupo.jp/problem/lca
#include "../../../Graph/LCA.hpp"
#include "../../../Others/FastIO.hpp"

int main() {
    FastIO io;
    int n, q;
    if (!io.read(n, q)) return 0;
    Tree<> tree(n);
    if (!tree.read_parents(io, 0, true)) return 1;
    const StaticLCA index(tree);
    while (q--) {
        int u, v;
        if (!io.read(u, v)) return 1;
        io.write(index.lca(u, v));
    }
}
