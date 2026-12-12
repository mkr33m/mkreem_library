// verification-helper: PROBLEM https://judge.yosupo.jp/problem/matrix_det_mod_2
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
    std::cout << a.det() << '\n';
}
