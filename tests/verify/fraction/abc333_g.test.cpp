// verification-helper: PROBLEM https://atcoder.jp/contests/abc333/tasks/abc333_g
#include "../../../Math/Fraction.hpp"
#include <iostream>

int main() {
    Fraction<> x;
    long long n;
    std::cin >> x >> n;
    auto ans = x.limit_denominator(n, true);
    std::cout << ans.num() << ' ' << ans.den() << '\n';
}
