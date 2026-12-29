// verification-helper: PROBLEM https://judge.yosupo.jp/problem/dynamic_tree_vertex_set_path_composite
#include "../../../DataStructure/LinkCutTree.hpp"
#include "../../../Math/ModInt.hpp"
#include "../../../Others/FastIO.hpp"
#include <vector>

using Mint = ModInt998244353;
struct Affine { Mint a, b; };
Affine op(Affine f, Affine g) { return {g.a * f.a, g.a * f.b + g.b}; }
Affine e() { return {1, 0}; }

int main() {
    FastIO io;
    io.try_map_input();
    int n, q;
    io.read(n, q);
    std::vector<Affine> a(n);
    for (auto& f : a) {
        int c, d;
        io.read(c, d);
        f = {Mint::raw(c), Mint::raw(d)};
    }
    LinkCutTree<Affine, op, e> tree(a);
    for (int i = 1; i < n; ++i) {
        int u, v;
        io.read(u, v);
        tree.link_unchecked(u, v);
    }
    while (q--) {
        int t, u, v, x;
        io.read(t, u, v, x);
        if (t == 0) {
            int y;
            io.read(y);
            tree.cut(u, v);
            tree.link_unchecked(x, y);
        } else if (t == 1) {
            tree.set(u, {Mint::raw(v), Mint::raw(x)});
        } else {
            const auto f = tree.prod(u, v);
            io.write((f.a * Mint::raw(x) + f.b).val());
        }
    }
}
