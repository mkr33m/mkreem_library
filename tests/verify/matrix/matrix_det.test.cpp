// verification-helper: PROBLEM https://judge.yosupo.jp/problem/matrix_det
#include "../../../Math/Matrix.hpp"
#include "yosupo_io.hpp"

int main() {
    using namespace matrix_io;
    using M = Mat<Mint>;
    int n = in.read();
    M a(n, n);
    in.matrix(a);
    out.write(a.det().val());
}
