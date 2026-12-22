// verification-helper: PROBLEM https://atcoder.jp/contests/abc296/tasks/abc296_d
#include <iostream>
#include "../../../Math/quotient_range.hpp"

int main() {
    ll n, m;
    std::cin >> n >> m;
    ll ans = -1;
    for (auto [b, l, r] : ceil_ranges(m, 1LL, n + 1)) {
        // 最小の b = ceil(m/a) が一定なので、a = l だけを試せばよい。
        if (b <= n && (ans == -1 || l * b < ans)) {
            ans = l * b;
        }
    }
    std::cout << ans << '\n';
}
