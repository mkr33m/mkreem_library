// verification-helper: PROBLEM https://atcoder.jp/contests/abc186/tasks/abc186_e
#include <iostream>
#include "../../../Math/crt.hpp"

int main() {
    int t;
    std::cin >> t;
    while (t--) {
        long long n, s, k;
        std::cin >> n >> s >> k;
        const auto [x, period] = math::linear_congruence(k, -s, n);
        std::cout << (period ? x : -1) << '\n';
    }
}
