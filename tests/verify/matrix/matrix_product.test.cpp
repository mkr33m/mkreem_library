// verification-helper: PROBLEM https://judge.yosupo.jp/problem/matrix_product
#include "../../../Math/Matrix.hpp"
#include "yosupo_io.hpp"

int main() {
    using namespace matrix_io;
    using M = Mat<Mint>;
    int n = in.read(), m = in.read(), k = in.read();
    M a(n, m), b(m, k);
    in.matrix(a);
    in.matrix(b);
    out.matrix(a * b);
}
