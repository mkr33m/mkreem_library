// verification-helper: PROBLEM https://judge.yosupo.jp/problem/dynamic_tree_vertex_set_path_composite
#include "../../../DataStructure/LinkCutTree.hpp"
#include "../../../Math/ModInt.hpp"
#include "../offline_dynamic_tree/io.hpp"
#include <utility>
#include <vector>

using Mint = ModInt998244353;
struct Affine { Mint a, b; };
Affine op(Affine f, Affine g) {
    auto b = (1ULL * g.a.val() * f.b.val() + g.b.val()) % 998244353;
    return {g.a * f.a, Mint::raw(b)};
}
Affine e() { return {1, 0}; }

int main() {
    FastIO io;
    io.try_map_input();
    int n, q;
    io.read(n, q);
    TreeInput input(io, 2 * n + 2 * (n - 1) + 4 * q);
    std::vector<Affine> a(n);
    for (auto& f : a) {
        int c = input.next(), d = input.next();
        f = {Mint::raw(c), Mint::raw(d)};
    }
    std::vector<std::pair<int, int>> edges(n - 1);
    for (auto& [u, v] : edges) { u = input.next(); v = input.next(); }
    LinkCutTree<Affine, op, e> tree(std::move(a), edges);
    while (q--) {
        int t = input.next(), u = input.next(), v = input.next(), x = input.next();
        if (t == 0) {
            input.extend(1);
            int y = input.next();
            tree.cut_unchecked(u, v);
            tree.link_unchecked(x, y);
        } else if (t == 1) {
            tree.set(u, {Mint::raw(v), Mint::raw(x)});
        } else {
            const auto f = tree.path_prod(u, v);
            io.write((f.a * Mint::raw(x) + f.b).val());
        }
    }
}
