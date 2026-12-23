// verification-helper: PROBLEM https://judge.yosupo.jp/problem/vertex_set_path_composite
#include "../../../Graph/EulerTourIndex.hpp"
#include "../../../DataStructure/Segtree.hpp"
#include <iostream>
#include <vector>

constexpr int mod = 998244353;
struct Affine {
    long long a = 1, b = 0;
    long long operator()(long long x) const { return (a * x + b) % mod; }
};
Affine chain(Affine f, Affine g) { return {g.a * f.a % mod, g(f.b)}; }
struct Both { Affine forward, backward; };
Both join(Both x, Both y) {
    return {chain(x.forward, y.forward), chain(y.backward, x.backward)};
}
Both identity() { return {}; }

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n, q;
    std::cin >> n >> q;
    std::vector<Affine> f(n);
    for (auto& x : f) std::cin >> x.a >> x.b;
    Tree<> t(n);
    for (int i = 1, u, v; i < n; ++i) {
        std::cin >> u >> v;
        t.add_edge(u, v);
    }
    HeavyLightDecomposition hld(t);
    std::vector<Both> values(n);
    for (int i = 0; i < n; ++i) values[hld.chain_pos(i)] = {f[i], f[i]};
    Segtree<Both, join, identity> seg(values);
    while (q--) {
        int type, u;
        std::cin >> type >> u;
        if (type == 0) {
            Affine a;
            std::cin >> a.a >> a.b;
            seg.set(hld.chain_pos(u), {a, a});
        } else {
            int v;
            long long x;
            std::cin >> v >> x;
            hld.for_each_path(u, v, [&](int l, int r, bool rev) {
                auto p = seg.prod(l, r);
                x = (rev ? p.backward : p.forward)(x);
            });
            std::cout << x << '\n';
        }
    }
}
