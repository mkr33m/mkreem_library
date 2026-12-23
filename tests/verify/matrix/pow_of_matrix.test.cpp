// verification-helper: PROBLEM https://judge.yosupo.jp/problem/pow_of_matrix
#include "../../../Math/MatrixPower.hpp"
#include "yosupo_io.hpp"

int main() {
    using namespace matrix_io;
    using M = Mat<Mint>;
    int n = in.read();
    long long k = in.read<long long>();
    M a(n, n);
    in.matrix(a);
    // 小さい指数では二分累乗の前計算も検証し、大きい指数では単発向けの窓法を使う。
    if (k < 65536) {
        MatrixPower<AddMulOps<Mint>> powers(a, k);
        out.matrix(powers.pow(k));
    } else {
        out.matrix(a.pow(k));
    }
}
