// verification-helper: PROBLEM https://atcoder.jp/contests/abc169/tasks/abc169_b
#include <iostream>
#include "../../../Math/math.hpp"

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n;
    std::cin >> n;
    constexpr std::uint64_t cap = 1000000000000000001ULL;
    std::uint64_t p = 1;
    while (n--) {
        std::uint64_t a;
        std::cin >> a;
        p = math::mul_cap(p, a, cap);
    }
    std::cout << (p == cap ? -1LL : ll(p)) << '\n';
}
