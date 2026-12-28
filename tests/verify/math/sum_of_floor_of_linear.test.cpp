// verification-helper: PROBLEM https://judge.yosupo.jp/problem/sum_of_floor_of_linear
#include <iostream>
#include "../../../Math/floor_sum.hpp"

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int t;
    std::cin >> t;
    while (t--) {
        long long n, m, a, b;
        std::cin >> n >> m >> a >> b;
        std::cout << math::floor_sum(n, m, a, b) << '\n';
    }
}
