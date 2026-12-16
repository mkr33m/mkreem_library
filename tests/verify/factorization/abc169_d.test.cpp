// verification-helper: PROBLEM https://atcoder.jp/contests/abc169/tasks/abc169_d
#include <iostream>
#include "../../../Math/prime_factorize_map.hpp"

int main() {
    long long n;
    std::cin >> n;
    int ans = 0;
    for (auto [p, e] : prime_factorize_map(n)) {
        for (int k = 1; k <= e; ++k) {
            e -= k;
            ++ans;
        }
    }
    std::cout << ans << '\n';
}
