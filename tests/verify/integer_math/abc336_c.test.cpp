// verification-helper: PROBLEM https://atcoder.jp/contests/abc336/tasks/abc336_c
#include <iostream>
#include "../../../Math/math.hpp"

int main() {
    std::uint64_t n;
    std::cin >> n;
    auto v = math::digits(n - 1, 5);
    for (int& d : v) d *= 2;
    std::cout << math::from_digits(v) << '\n';
}
