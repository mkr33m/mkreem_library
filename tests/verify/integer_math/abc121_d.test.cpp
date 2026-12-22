// verification-helper: PROBLEM https://atcoder.jp/contests/abc121/tasks/abc121_d
#include <iostream>
#include "../../../Math/math.hpp"

int main() {
    std::uint64_t l, r;
    std::cin >> l >> r;
    std::cout << math::xor_range(l, r + 1) << '\n';
}
