// verification-helper: PROBLEM https://atcoder.jp/contests/abc180/tasks/abc180_c
#include <iostream>
#include "../../../Math/enum_divisors.hpp"

int main() {
    long long n;
    std::cin >> n;
    for (auto d : enum_divisors(n)) std::cout << d << '\n';
}
