// verification-helper: PROBLEM https://atcoder.jp/contests/abc005/tasks/abc005_4
#include <algorithm>
#include <iostream>

#include "../../../DataStructure/PrefixSum2D.hpp"

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n;
    std::cin >> n;
    std::vector<std::vector<int>> values(n, std::vector<int>(n));
    for (auto& row : values) for (int& x : row) std::cin >> x;
    PrefixSum2D prefix(values);
    std::vector<int> best(n * n + 1);
    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < n; ++j) {
            for (int bottom = i + 1; bottom <= n; ++bottom) {
                for (int right = j + 1; right <= n; ++right) {
                    const int area = (bottom - i) * (right - j);
                    best[area] = std::max(best[area], prefix.sum(i, bottom, j, right));
                }
            }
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
