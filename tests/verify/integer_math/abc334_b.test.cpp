// verification-helper: PROBLEM https://atcoder.jp/contests/abc334/tasks/abc334_b
#include <iostream>
#include "../../../Math/math.hpp"

int main() {
    ll a, m, l, r;
    std::cin >> a >> m >> l >> r;
    std::cout << math::count_congruent(l, r + 1, m, a) << '\n';
}
