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
    // 各操作の最小フィールド数だけを先に数え、追加の引数は種類が判明してから数える。
    int remaining = 2 * (n - 1) + 4 * q, pos = 0, len = 0;
    unsigned buf[4096];
    auto next = [&]() {
        if (pos == len) {
            pos = 0;
            len = std::min(4096, remaining);
            io.read_n(buf, len);
        }
        --remaining;
        return int(buf[pos++]);
    };
    std::vector<std::pair<int, int>> edges(n - 1);
    for (auto& [u, v] : edges) { u = next(); v = next(); }
    OfflineDynamicTreePath<Affine, op, e> tree(std::move(a), std::move(edges));
    tree.reserve(q);
    std::vector<Mint> args;
    args.reserve(q);
    while (q--) {
        int t = next(), u = next(), v = next(), x = next();
        if (t == 0) {
            ++remaining;
            int y = next();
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
