// verification-helper: PROBLEM https://atcoder.jp/contests/abc230/tasks/abc230_e
#include <iostream>
#include "../../../Math/quotient_range.hpp"

int main() {
    ll n;
    std::cin >> n;
    std::cout << sum_quotients(n) << '\n';
}
