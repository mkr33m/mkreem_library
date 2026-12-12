// verification-helper: PROBLEM https://judge.yosupo.jp/problem/matrix_product_mod_2
#include "../../../Math/BinaryMatrix.hpp"
#include <iostream>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    using M = BinaryMatrix;
    int n, m, k;
    std::cin >> n >> m >> k;
    M a(n, m), b(m, k);
    std::cin >> a >> b;
    std::cout << a * b << '\n';
}
