// verification-helper: PROBLEM https://atcoder.jp/contests/abc357/tasks/abc357_d
#include <iostream>
#include "../../../Math/math.hpp"

int main() {
    long long n;
    std::cin >> n;
    constexpr int mod = 998244353;
    const auto r = math::pow_mod(10, math::digit_count(n), mod);
    const auto sum = (math::pow_mod(r, n, mod) - 1) * math::inv_mod(r - 1, mod) % mod;
    std::cout << n % mod * sum % mod << '\n';
}
