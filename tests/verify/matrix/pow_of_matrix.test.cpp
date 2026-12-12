// verification-helper: PROBLEM https://judge.yosupo.jp/problem/pow_of_matrix
#include "../../../Math/MatrixPower.hpp"
#include <atcoder/modint>
#include <iostream>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    using mint = atcoder::modint998244353;
    using M = Mat<mint>;
    int n;
    long long k;
    std::cin >> n >> k;
    M a(n, n);
    std::cin >> a;
    MatrixPower<AddMulOps<mint>> powers(a, k);
    std::cout << powers.pow(k) << '\n';
}
