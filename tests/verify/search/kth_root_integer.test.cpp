// verification-helper: PROBLEM https://judge.yosupo.jp/problem/kth_root_integer
#include <cstdint>
#include <iostream>
#include "../../../Algorithm/exponential_search.hpp"

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int t;
    std::cin >> t;
    while (t--) {
        std::uint64_t a;
        int k;
        std::cin >> a >> k;
        auto feasible = [&](std::uint64_t x) {
            __uint128_t p = 1;
            for (int i = 0; i < k; ++i) {
                p *= x;  // 直前の積は a 以下
                if (p > a) return false;
            }
            return true;
        };
        std::cout << *unbounded_last_true(std::uint64_t(0), feasible) << '\n';
    }
}
