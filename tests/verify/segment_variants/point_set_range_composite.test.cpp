// verification-helper: PROBLEM https://judge.yosupo.jp/problem/point_set_range_composite
#include "../../../DataStructure/DynamicSegtree.hpp"
#include "../../../Others/Monoid.hpp"
#include "../../../Math/ModInt.hpp"
#include <iostream>

using Mint = ModInt998244353;
using Affine = monoid::Affine<Mint>;

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n, q;
    std::cin >> n >> q;
    DynamicSegtree<Affine, Affine::op, Affine::e, int> seg(n);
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
            std::cout << f(b).val() << '\n';
        }
    }
}
