// verification-helper: PROBLEM https://judge.yosupo.jp/problem/inverse_matrix
#include "../../../Math/Matrix.hpp"
#include "yosupo_io.hpp"

int main() {
    using namespace matrix_io;
    using M = Mat<Mint>;
    int n = in.read();
    M a(n, n);
    in.matrix(a);
    if (auto inv = a.inv()) out.matrix(*inv);
    else out.write(-1);
}
