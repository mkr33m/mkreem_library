// verification-helper: PROBLEM https://judge.yosupo.jp/problem/inverse_matrix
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
    if (auto inv = a.inv()) std::cout << *inv << '\n';
    else std::cout << -1 << '\n';
}
