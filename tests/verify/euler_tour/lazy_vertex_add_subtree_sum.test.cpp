// verification-helper: PROBLEM https://judge.yosupo.jp/problem/vertex_add_subtree_sum
#include "../../../Graph/EulerTour_Lazy.hpp"
#include <iostream>
#include <vector>

struct Sum {
    long long value, count;
};
Sum add(Sum x, Sum y) { return {x.value + y.value, x.count + y.count}; }
Sum zero() { return {0, 0}; }
Sum shift(long long d, Sum x) { return {x.value + d * x.count, x.count}; }
long long compose(long long x, long long y) { return x + y; }
long long no_shift() { return 0; }

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    int n, q;
    std::cin >> n >> q;
    std::vector<Sum> values(n, {0, 1});
    for (auto& x : values) std::cin >> x.value;
    Tree<> tree(n);
    for (int v = 1; v < n; ++v) {
        int p;
        std::cin >> p;
        tree.add_edge(p, v);
    }
    EulerTour_Lazy<Sum, add, zero, long long, shift, compose, no_shift> tour(tree, values, std::vector<Sum>(n - 1, zero()));
    while (q--) {
        int type, u;
        std::cin >> type >> u;
        if (type == 0) {
            long long delta;
            std::cin >> delta;
            tour.apply_vertex(u, delta);
        } else {
            std::cout << tour.prod_subtree_vertex(u).value << '\n';
        }
    }
}
