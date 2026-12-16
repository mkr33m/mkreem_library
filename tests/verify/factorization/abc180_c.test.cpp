// verification-helper: PROBLEM https://atcoder.jp/contests/abc180/tasks/abc180_c
#include <iostream>
#include "../../../Math/enum_divisors.hpp"

int main() {
    long long n;
    std::cin >> n;
    const auto d = enum_divisors(n);
    for (int i = 0; i < int(d.size()); i += 2) std::cout << d[i] << '\n';
    for (int i = int(d.size() / 2) * 2 - 1; i >= 0; i -= 2) std::cout << d[i] << '\n';
}
