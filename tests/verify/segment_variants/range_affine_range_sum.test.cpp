// verification-helper: PROBLEM https://judge.yosupo.jp/problem/range_affine_range_sum
#include "../../../DataStructure/LazySegtree.hpp"
#include "../../../Math/ModInt.hpp"
#include <iostream>
#include <vector>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    using Mint = ModInt998244353;
    int n, q;
    std::cin >> n >> q;
    std::vector<Mint> a(n);
    for (auto& x : a) {
        int v;
        std::cin >> v;
        x = v;
    }
    RangeAffineSum<Mint> seg(a);
    while (q--) {
        int type, l, r;
        std::cin >> type >> l >> r;
        if (type == 0) {
            int b, c;
            std::cin >> b >> c;
            seg.apply(l, r, b, c);
        } else std::cout << seg.sum(l, r).val() << '\n';
    }
}
