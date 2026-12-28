// verification-helper: PROBLEM https://judge.yosupo.jp/problem/range_affine_range_sum
#include "../../../DataStructure/LazySegtree.hpp"
#include "../../../Others/FastIO.hpp"
#include "../../../Math/ModInt.hpp"
#include <vector>

using Mint = ModInt998244353;
struct Affine {
    Mint a, b;
    bool operator==(Affine f) const { return a == f.a && b == f.b; }
};

Affine id() { return {1, 0}; }
Mint op(Mint x, Mint y) { return x + y; }
Mint e() { return 0; }
Mint mapping(Affine f, Mint x, int len) { return f.a * x + f.b * len; }
Affine composition(Affine f, Affine g) { return {f.a * g.a, f.a * g.b + f.b}; }

int main() {
    FastIO io;
    int n, q;
    if (!io.read(n, q)) return 1;
    std::vector<Mint> a(n);
    for (auto& x : a) {
        int v;
        if (!io.read(v)) return 1;
        x = Mint::raw(v);
    }
    LazySegtree<Mint, op, e, Affine, mapping, composition, id> seg(a);
    while (q--) {
        int type, l, r;
        if (!io.read(type, l, r)) return 1;
        if (type == 0) {
            int b, c;
            if (!io.read(b, c)) return 1;
            seg.apply(l, r, {Mint::raw(b), Mint::raw(c)});
        } else {
            io.write(seg.prod(l, r).val());
        }
    }
}
