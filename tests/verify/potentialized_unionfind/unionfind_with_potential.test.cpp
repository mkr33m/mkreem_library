// verification-helper: PROBLEM https://judge.yosupo.jp/problem/unionfind_with_potential
#include "../../../DataStructure/Potentialized_UnionFind.hpp"
#include "../../../Math/ModInt.hpp"
#include <iostream>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n, q;
    std::cin >> n >> q;
    WeightedUnionFind<ModInt998244353> uf(n);
    while (q--) {
        int t, u, v;
        std::cin >> t >> u >> v;
        if (t == 0) {
            int x;
            std::cin >> x;
            std::cout << uf.add_constraint(u, v, x) << '\n';
        } else {
            auto d = uf.try_diff(u, v);
            std::cout << (d ? int(d->val()) : -1) << '\n';
        }
    }
}
