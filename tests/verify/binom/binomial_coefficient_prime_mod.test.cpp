// verification-helper: PROBLEM https://judge.yosupo.jp/problem/binomial_coefficient_prime_mod
#include <algorithm>
#include <iostream>
#include <atcoder/modint>
#include "../../../Math/BinomMod.hpp"

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int t, p;
    std::cin >> t >> p;
    using mint = atcoder::modint;
    mint::set_mod(p);
    const BinomMod<mint> c(std::min(p - 1, 9999999));
    while (t--) {
        int n, k;
        std::cin >> n >> k;
        std::cout << c.val(n, k).val() << '\n';
    }
}
