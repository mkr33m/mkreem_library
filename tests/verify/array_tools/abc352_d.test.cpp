// verification-helper: PROBLEM https://atcoder.jp/contests/abc352/tasks/abc352_d
#include <algorithm>
#include <iostream>
#include <vector>
#include "../../../Algorithm/SlidingWindow.hpp"

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n, k;
    std::cin >> n >> k;
    std::vector<int> pos(n);
    for (int i = 0, x; i < n; ++i) {
        std::cin >> x;
        pos[x - 1] = i;
    }
    auto lo = sliding_min(pos, k), hi = sliding_max(pos, k);
    int ans = n;
    for (int i = 0; i <= n - k; ++i) ans = std::min(ans, hi[i] - lo[i]);
    std::cout << ans << '\n';
}
