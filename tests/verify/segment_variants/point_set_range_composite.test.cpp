// verification-helper: PROBLEM https://judge.yosupo.jp/problem/point_set_range_composite
#include "../../../DataStructure/DynamicSegtree.hpp"
#include <atcoder/modint>
#include <iostream>

using Mint = atcoder::modint998244353;
struct Affine { Mint a, b; };
Affine compose(Affine f, Affine g) { return {g.a * f.a, g.a * f.b + g.b}; }
Affine id() { return {1, 0}; }

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n, q;
    std::cin >> n >> q;
    DynamicSegtree<Affine, compose, id, int> seg(n);
    seg.reserve(n);
    for (int i = 0; i < n; ++i) {
        int a, b;
        std::cin >> a >> b;
        seg.set(i, {a, b});
    }
    while (q--) {
        int type, i, a, b;
        std::cin >> type >> i >> a >> b;
        if (type == 0) seg.set(i, {a, b});
        else {
            auto f = seg.prod(i, a);
            std::cout << (f.a * b + f.b).val() << '\n';
        }
    }
}
