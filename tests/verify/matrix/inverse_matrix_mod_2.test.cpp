// verification-helper: PROBLEM https://judge.yosupo.jp/problem/inverse_matrix_mod_2
#include "../../../Math/BinaryMatrix.hpp"
#include <iostream>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    using M = BinaryMatrix;
    int n;
    std::cin >> n;
    M a(n, n);
    std::cin >> a;
    if (auto inv = a.inv()) std::cout << *inv << '\n';
    else std::cout << -1 << '\n';
}
