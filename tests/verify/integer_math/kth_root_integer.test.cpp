// verification-helper: PROBLEM https://judge.yosupo.jp/problem/kth_root_integer
#include <cstdint>
#include <iostream>
#include "../../../Math/math.hpp"

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int t;
    std::cin >> t;
    while (t--) {
        std::uint64_t a;
        int k;
        std::cin >> a >> k;
        std::cout << (k == 2 ? math::sqrt_floor(a) : math::kth_root_integer(a, k)) << '\n';
    }
}
