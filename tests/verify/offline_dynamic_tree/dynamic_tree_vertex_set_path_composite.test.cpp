// verification-helper: PROBLEM https://judge.yosupo.jp/problem/dynamic_tree_vertex_set_path_composite
#include "../../../DataStructure/OfflineDynamicTreePath.hpp"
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
    std::vector<std::pair<int, int>> edges(n - 1);
    for (auto& [u, v] : edges) io.read(u, v);
    OfflineDynamicTreePath<Affine, op, e> tree(std::move(a), std::move(edges));
    tree.reserve(q);
    std::vector<Mint> args;
    args.reserve(q);
    while (q--) {
        int t, u, v, x;
        io.read(t, u, v, x);
        if (t == 0) {
            int y;
            io.read(y);
            tree.relink(u, v, x, y);
        } else if (t == 1) {
            tree.set(u, {Mint::raw(v), Mint::raw(x)});
        } else {
            tree.query_prod(u, v);
            args.push_back(Mint::raw(x));
        }
    }
    int k = 0;
    for (auto f : tree.solve()) io.write((f.a * args[k++] + f.b).val());
}
