// verification-helper: PROBLEM https://judge.yosupo.jp/problem/vertex_add_subtree_sum
#include "../../../Graph/EulerTour_Monoid.hpp"
#include <iostream>
#include <vector>

long long add(long long x, long long y) { return x + y; }
long long zero() { return 0; }

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    int n, q;
    std::cin >> n >> q;
    std::vector<long long> values(n);
    for (auto& x : values) std::cin >> x;
    Tree<> tree(n);
    for (int v = 1; v < n; ++v) {
        int p;
        std::cin >> p;
        tree.add_edge(p, v);
    }
    EulerTour_Monoid<long long, add, zero> tour(tree, values);
    while (q--) {
        int type, u;
        std::cin >> type >> u;
        if (type == 0) {
            long long delta;
            std::cin >> delta;
            tour.add_vertex(u, delta);
        } else {
            std::cout << tour.prod_subtree_vertex(u) << '\n';
        }
    }
}
