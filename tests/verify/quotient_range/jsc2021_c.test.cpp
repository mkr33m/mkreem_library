// verification-helper: PROBLEM https://atcoder.jp/contests/jsc2021/tasks/jsc2021_c
#include <iostream>
#include "../../../Math/quotient_range.hpp"

int main() {
    ll a, b;
    std::cin >> a >> b;
    ll ans = 0;
    // [a, b] に d の倍数が 2 個以上あるような最大の d を探す。
    for (auto [qa, qb, l, r] : joint_quotient_ranges(a - 1, b, 1LL, b - a + 1)) {
        if (qb - qa >= 2) {
            ans = r - 1;
        }
    }
    std::cout << ans << '\n';
}
