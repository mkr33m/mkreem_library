// verification-helper: PROBLEM https://judge.yosupo.jp/problem/binomial_coefficient
#include <iostream>
#include "../../../Math/BinomAnyMod.hpp"

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int t, m;
    std::cin >> t >> m;
    const BinomAnyMod c(m);
    while (t--) {
        long long n, k;
        std::cin >> n >> k;
        std::cout << c(n, k) << '\n';
    }
}
