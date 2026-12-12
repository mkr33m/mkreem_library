// verification-helper: PROBLEM https://judge.yosupo.jp/problem/matrix_det
#include "../../../Math/Matrix.hpp"
#include <atcoder/modint>
#include <iostream>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    using mint = atcoder::modint998244353;
    using M = Mat<mint>;
    int n;
    std::cin >> n;
    M a(n, n);
    std::cin >> a;
    std::cout << a.det().val() << '\n';
}
