// verification-helper: PROBLEM https://judge.u-aizu.ac.jp/onlinejudge/description.jsp?id=DSL_1_B
#include "../../../DataStructure/Potentialized_UnionFind.hpp"
#include <iostream>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n, q;
    std::cin >> n >> q;
    WeightedUnionFind<long long> uf(n);
    while (q--) {
        int t, x, y;
        std::cin >> t >> x >> y;
        // AOJ は a[y] - a[x] を指定する。
        if (t == 0) {
            long long z;
            std::cin >> z;
            uf.merge(y, x, z);
        } else if (auto d = uf.try_diff(y, x)) {
            std::cout << *d << '\n';
        } else {
            std::cout << "?\n";
        }
    }
}
