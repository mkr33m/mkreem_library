// verification-helper: PROBLEM https://judge.yosupo.jp/problem/vertex_set_path_composite
#include "../../../Graph/HeavyLightLazy.hpp"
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

// 各項を f に代入する作用。点への適用では n == 1。
Affine repeat_map(Affine f, Affine, int n) {
    if (n == 1) return f;
    auto result = identity_map();
    for (; n; n >>= 1, f = compose(f, f))
        if (n & 1) result = compose(result, f);
    return result;
}
Affine overwrite(Affine f, Affine) { return f; }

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
    HeavyLightLazyMonoid<Affine, compose, identity_map, Affine, repeat_map, overwrite> hld(tree, values);
    while (q--) {
        int type, u;
        std::cin >> type >> u;
        if (type == 0) {
            Affine f;
            std::cin >> f.a >> f.b;
            hld.apply_path(u, u, f);
        } else {
            int v;
            long long x;
            std::cin >> v >> x;
            Affine f = hld.prod_path(u, v);
            std::cout << (f.a * x + f.b) % mod << '\n';
        }
    }
}
