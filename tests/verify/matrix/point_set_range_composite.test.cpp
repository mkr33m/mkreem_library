// verification-helper: PROBLEM https://judge.yosupo.jp/problem/point_set_range_composite
#include "yosupo_io.hpp"
#include <atcoder/segtree>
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
    using namespace matrix_io;
    int n = in.read(), q = in.read();
    std::vector<M> a(n);
    for (auto& f : a) {
        int x = in.read(), y = in.read();
        f = affine(x,y);
    }
    atcoder::segtree<M, compose, identity> seg(a);
    while (q--) {
        int t = in.read(), x = in.read(), y = in.read(), z = in.read();
        if (t == 0) seg.set(x, affine(y,z));
        else out.write(seg.prod(x,y).apply({z,1})[0].val());
    }
}
