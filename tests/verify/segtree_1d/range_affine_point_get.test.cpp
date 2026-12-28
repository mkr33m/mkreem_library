// verification-helper: PROBLEM https://judge.yosupo.jp/problem/range_affine_point_get
#include "../../../DataStructure/DualSegtree.hpp"
#include "../../../Math/ModInt.hpp"
#include <iostream>
#include <vector>

using Mint = ModInt998244353;
struct Affine { Mint a, b; };
Mint mapping(Affine f, Mint x) { return f.a * x + f.b; }
Affine composition(Affine f, Affine g) { return {f.a * g.a, f.a * g.b + f.b}; }
Affine id() { return {1, 0}; }

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n, q;
    std::cin >> n >> q;
    std::vector<Mint> a(n);
    for (auto& x : a) {
        int v;
        std::cin >> v;
        x = v;
    }
    DualSegtreeAction<Mint, Affine, mapping, composition, id> seg(a);
    while (q--) {
        int type, l;
        std::cin >> type >> l;
        if (type == 0) {
            int r, b, c;
            std::cin >> r >> b >> c;
            seg.apply(l, r, {b, c});
        } else std::cout << seg.get(l).val() << '\n';
    }
}
