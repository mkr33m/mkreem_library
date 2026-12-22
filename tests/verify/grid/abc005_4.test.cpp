// verification-helper: PROBLEM https://atcoder.jp/contests/abc005/tasks/abc005_4
#include <algorithm>
#include <iostream>

#include "../../../DataStructure/PrefixSum2D.hpp"

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n;
    std::cin >> n;
    const auto prefix = PrefixSum2D<int>::read(n, n);
    std::vector<int> best(n * n + 1);
    for (int h = 1; h <= n; ++h) {
        for (int w = 1; w <= n; ++w) {
            int& current = best[h * w];
            prefix.for_each_window(h, w, [&](int, int, int x) { current = std::max(current, x); });
        }
    }
    for (int p = 1; p <= n * n; ++p) best[p] = std::max(best[p], best[p - 1]);
    int q;
    std::cin >> q;
    while (q--) {
        int p;
        std::cin >> p;
        std::cout << best[p] << '\n';
    }
}
