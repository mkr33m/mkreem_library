// verification-helper: PROBLEM https://atcoder.jp/contests/abc156/tasks/abc156_d
#include <iostream>
#include "../../../Math/ModInt.hpp"
#include "../../../Math/Binom.hpp"

int main() {
    int n, a, b;
    std::cin >> n >> a >> b;
    using mint = ModInt1000000007;
    const BinomMod<mint> c(b);
    mint ans = mint(2).pow(n) - 1 - c.comb_large(n, a) - c.comb_large(n, b);
    std::cout << ans.val() << '\n';
}
