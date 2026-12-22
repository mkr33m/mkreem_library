// verification-helper: PROBLEM https://judge.yosupo.jp/problem/vertex_add_path_sum
#include "../../../Graph/EulerTour_AbelianGroup.hpp"
#include <iostream>
#include <vector>

long long add(long long x, long long y) { return x + y; }
long long zero() { return 0; }
long long neg(long long x) { return -x; }

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    int n, q;
    std::cin >> n >> q;
    std::vector<long long> values(n);
    for (auto& x : values) std::cin >> x;
    Tree<> tree(n);
    for (int v = 1; v < n; ++v) {
        int a, b;
        std::cin >> a >> b;
        tree.add_edge(a, b);
    }
    EulerTour_AbelianGroup<long long, add, zero, neg> tour(tree, values);
    while (q--) {
        int type, u;
        std::cin >> type >> u;
        if (type == 0) {
            long long delta;
            std::cin >> delta;
            tour.add_vertex(u, delta);
        } else {
            int v;
            std::cin >> v;
            std::cout << tour.path_prod_vertex(u, v) << '\n';
        }
    }
}
