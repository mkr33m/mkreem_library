// verification-helper: PROBLEM https://judge.yosupo.jp/problem/lca
#include "../../../Graph/LCA.hpp"
#include "../../../Graph/VirtualTree.hpp"
#include <cassert>
#include <iostream>
#include <vector>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n, q;
    std::cin >> n >> q;
    Tree<> t(n);
    for (int v = 1, p; v < n; ++v) {
        std::cin >> p;
        t.add_directed_edge(p, v);
    }
    t.build();
    EulerTourIndex index(t);
    LCA lca(t);
    VirtualTree vt;
    std::vector<int> pair(2);
    while (q--) {
        std::cin >> pair[0] >> pair[1];
        vt.build(index, pair);
        int a = vt.vertex[0];
        assert(a == lca.lca(pair[0], pair[1]));
        assert(lca.is_ancestor(a, pair[0]) && lca.is_ancestor(a, pair[1]));
        assert(lca.is_on_path(pair[0], pair[1], a));
        std::cout << a << '\n';
    }
}
