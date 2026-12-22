// verification-helper: PROBLEM https://judge.yosupo.jp/problem/vertex_set_path_composite
#include "../../../Graph/EulerTour_Monoid.hpp"
#include <iostream>
#include <vector>

struct Affine {
    long long a, b;
};

constexpr long long mod = 998244353;
Affine compose(Affine f, Affine g) {
    return {g.a * f.a % mod, (g.a * f.b + g.b) % mod};
}
Affine identity_map() { return {1, 0}; }

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    int n, q;
    std::cin >> n >> q;
    std::vector<Affine> values(n);
    for (auto& x : values) std::cin >> x.a >> x.b;
    Tree<> tree(n);
    for (int v = 1; v < n; ++v) {
        int a, b;
        std::cin >> a >> b;
        tree.add_edge(a, b);
    }
    EulerTour_Monoid<Affine, compose, identity_map> tour(tree, values, std::vector<Affine>(n - 1, identity_map()));
    while (q--) {
        int type, u;
        std::cin >> type >> u;
        if (type == 0) {
            Affine f;
            std::cin >> f.a >> f.b;
            tour.set_vertex(u, f);
        } else {
            int v;
            long long x;
            std::cin >> v >> x;
            Affine f = tour.path_prod_vertex(u, v);
            std::cout << (f.a * x + f.b) % mod << '\n';
        }
    }
}
