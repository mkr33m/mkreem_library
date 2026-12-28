// verification-helper: PROBLEM https://judge.yosupo.jp/problem/point_set_range_composite
#include "yosupo_io.hpp"
#include "../../../DataStructure/Segtree.hpp"
#include "../../../Math/StaticMatrix.hpp"

using M = StaticMatrix<AddMulOps<matrix_io::Mint>, 2>;
M identity() { return M::identity(); }
M compose(M left, M right) { return right * left; }
M affine(int a, int b) {
    M f = identity();
    f[0] = {matrix_io::Mint::raw(a), matrix_io::Mint::raw(b)};
    return f;
}

int main() {
    using namespace matrix_io;
    int n = in.read(), q = in.read();
    Segtree<M, compose, identity> seg(n, [](int) {
        int x = in.read(), y = in.read();
        return affine(x, y);
    });
    while (q--) {
        int t = in.read(), x = in.read(), y = in.read(), z = in.read();
        if (t == 0) seg.set(x, affine(y,z));
        else out.write(seg.prod(x,y).apply({z,1})[0].val());
    }
}
