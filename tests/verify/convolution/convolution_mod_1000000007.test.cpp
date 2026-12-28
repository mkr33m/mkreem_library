// verification-helper: PROBLEM https://judge.yosupo.jp/problem/convolution_mod_1000000007
#include "../../../Math/convolution.hpp"
#include <iostream>
#include <vector>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n, m;
    std::cin >> n >> m;
    std::vector<int> a(n), b(m);
    for (int& x : a) std::cin >> x;
    for (int& x : b) std::cin >> x;
    const auto c = ::convolution<1000000007>(a, b);
    for (int i = 0; i < n + m - 1; ++i)
        std::cout << c[i] << (i == n + m - 2 ? '\n' : ' ');
}
