// verification-helper: PROBLEM https://judge.yosupo.jp/problem/point_set_range_composite
#include <cstdint>
#include <iostream>
#include <vector>
#include "../../../DataStructure/Segtree.hpp"

constexpr unsigned mod = 998244353;
struct Affine { unsigned a, b; };
Affine compose(Affine x, Affine y) {
    return {unsigned(std::uint64_t(x.a) * y.a % mod),
            unsigned((std::uint64_t(x.b) * y.a + y.b) % mod)};
}
Affine identity() { return {1, 0}; }

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n, q;
    std::cin >> n >> q;
    std::vector<Affine> a(n);
    for (auto& f : a) std::cin >> f.a >> f.b;
    Segtree<Affine, compose, identity> seg(a);
    while (q--) {
        int t, l;
        unsigned r, x;
        std::cin >> t >> l >> r >> x;
        if (t == 0) seg.set(l, {r, x});
        else {
            auto f = seg.prod(l, int(r));
            std::cout << (std::uint64_t(f.a) * x + f.b) % mod << '\n';
        }
    }
}
