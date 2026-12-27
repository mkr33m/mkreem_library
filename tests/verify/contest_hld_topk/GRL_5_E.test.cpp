// verification-helper: PROBLEM https://judge.u-aizu.ac.jp/onlinejudge/description.jsp?id=GRL_5_E
#include "../../../Graph/HeavyLightLazy.hpp"
#include <iostream>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    int n, q;
    std::cin >> n;
    Tree<> tree(n);
    for (int v = 0; v < n; ++v) {
        int k;
        std::cin >> k;
        while (k--) {
            int child;
            std::cin >> child;
            tree.add_directed_edge(v, child, 0);
        }
    }
    HeavyLightLazy<> hld(tree, HeavyLightTarget::Edge);
    std::cin >> q;
    while (q--) {
        int type, v;
        std::cin >> type >> v;
        if (type == 0) {
            int w;
            std::cin >> w;
            hld.add_path(0, v, w);
        } else {
            std::cout << hld.sum_path(0, v) << '\n';
        }
    }
}
