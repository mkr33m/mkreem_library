// verification-helper: PROBLEM https://judge.yosupo.jp/problem/unionfind_with_potential_non_commutative_group
#include "../../../DataStructure/Potentialized_UnionFind.hpp"
#include <array>
#include "../../../Math/ModInt.hpp"
#include <iostream>

struct MatrixGroup {
    using S = std::array<ModInt998244353, 4>;
    static S e() { return {1, 0, 0, 1}; }
    static S op(const S& x, const S& y) {
        return {x[0] * y[0] + x[1] * y[2], x[0] * y[1] + x[1] * y[3],
                x[2] * y[0] + x[3] * y[2], x[2] * y[1] + x[3] * y[3]};
    }
    static S inv(const S& x) {
        // すべての入力行列の行列式は 1。
        return {x[3], -x[1], -x[2], x[0]};
    }
};

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n, q;
    std::cin >> n >> q;
    Potentialized_UnionFind<MatrixGroup> uf(n);
    while (q--) {
        int t, u, v;
        std::cin >> t >> u >> v;
        if (t == 0) {
            int a, b, c, d;
            std::cin >> a >> b >> c >> d;
            std::cout << uf.add_constraint(u, v, {a, b, c, d}) << '\n';
        } else if (auto x = uf.try_diff(u, v)) {
            for (int i = 0; i < 4; ++i) {
                std::cout << (*x)[i].val() << (i == 3 ? '\n' : ' ');
            }
        } else {
            std::cout << "-1\n";
        }
    }
}
