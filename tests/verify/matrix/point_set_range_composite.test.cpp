// verification-helper: PROBLEM https://judge.yosupo.jp/problem/point_set_range_composite
#include <atcoder/modint>
#include <atcoder/segtree>
#include <iostream>
#include "../../../Math/StaticMatrix.hpp"

using M = StaticMatrix<AddMulOps<atcoder::modint998244353>, 2>;
M identity() { return M::identity(); }
M compose(M left, M right) { return right * left; }
M affine(int a, int b) {
    M f = identity();
    f[0] = {a,b};
    return f;
}

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n, q;
    std::cin >> n >> q;
    std::vector<M> a(n);
    for (auto& f : a) {
        int x, y;
        std::cin >> x >> y;
        f = affine(x,y);
    }
    atcoder::segtree<M, compose, identity> seg(a);
    while (q--) {
        int t, x, y, z;
        std::cin >> t >> x >> y >> z;
        if (t == 0) seg.set(x, affine(y,z));
        else std::cout << seg.prod(x,y).apply({z,1})[0].val() << '\n';
    }
}
