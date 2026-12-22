// verification-helper: PROBLEM https://atcoder.jp/contests/abc172/tasks/abc172_d
#include <iostream>
#include "../../../Math/quotient_range.hpp"

int main() {
    ll n;
    std::cin >> n;
    __int128_t ans = 0;
    // a * b <= n を満たすすべての正整数の組について a * b を足す。
    for (auto block : floor_ranges(n)) {
        ans += block.sum_i() * block.q * (block.q + 1) / 2;
    }
    std::cout << ans << '\n';
}
