// verification-helper: PROBLEM https://judge.yosupo.jp/problem/bitwise_xor_convolution
#include "../../../Math/bitwise_convolution.hpp"
#include "../../../Math/ModInt.hpp"
#include <iostream>
#include <vector>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    using mint = ModInt998244353;
    int n;
    std::cin >> n;
    const int size = 1 << n;
    std::vector<mint> a(size), b(size);
    for (int i = 0, x; i < size; ++i) {
        std::cin >> x;
        a[i] = x;
    }
    for (int i = 0, x; i < size; ++i) {
        std::cin >> x;
        b[i] = x;
    }
    auto c = xor_convolution(a, b);
    for (int i = 0; i < size; ++i)
        std::cout << c[i].val() << (i + 1 == size ? '\n' : ' ');
}
