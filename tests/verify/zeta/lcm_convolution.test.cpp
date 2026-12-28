// verification-helper: PROBLEM https://judge.yosupo.jp/problem/lcm_convolution
#include "../../../Math/divisor_transform.hpp"
#include "../../../Math/ModInt.hpp"
#include <iostream>
#include <vector>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    using mint = ModInt998244353;
    int n;
    std::cin >> n;
    const int size = n + 1;
    std::vector<mint> a(size), b(size);
    for (int i = 1, x; i < size; ++i) {
        std::cin >> x;
        a[i] = x;
    }
    for (int i = 1, x; i < size; ++i) {
        std::cin >> x;
        b[i] = x;
    }
    auto c = lcm_convolution(a, b);
    for (int i = 1; i < size; ++i)
        std::cout << c[i].val() << (i + 1 == size ? '\n' : ' ');
}
