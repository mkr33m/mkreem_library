// verification-helper: PROBLEM https://judge.yosupo.jp/problem/matrix_product
#include "../../../Math/Matrix.hpp"
#include <atcoder/modint>
#include <iostream>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    using mint = atcoder::modint998244353;
    using M = Mat<mint>;
    int n, m, k;
    std::cin >> n >> m >> k;
    M a(n, m), b(m, k);
    std::cin >> a >> b;
    std::cout << a * b << '\n';
}
