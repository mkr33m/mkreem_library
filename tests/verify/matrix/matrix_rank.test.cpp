// verification-helper: PROBLEM https://judge.yosupo.jp/problem/matrix_rank
#include "../../../Math/Matrix.hpp"
#include "yosupo_io.hpp"

int main() {
    using namespace matrix_io;
    using M = Mat<Mint>;
    int n = in.read(), m = in.read();
    M a(n, m);
    in.matrix(a);
    out.write(a.rank());
}
