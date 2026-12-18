// verification-helper: PROBLEM https://atcoder.jp/contests/abc318/tasks/abc318_d
#include <algorithm>
#include <iostream>
#include "../../../Algorithm/combinatorial_enumeration.hpp"

int main() {
    int n, weight[16][16]{};
    std::cin >> n;
    for (int i = 0; i < n; ++i)
        for (int j = i + 1; j < n; ++j) std::cin >> weight[i][j];
    long long best = 0;
    // 全辺が正なので、選ぶ辺数は最大にしてよい。
    for_each_partial_pairing(n, n / 2, [&](const auto& a) {
        long long sum = 0;
        for (int i = 0; i + 1 < n; i += 2) sum += weight[a[i]][a[i + 1]];
        best = std::max(best, sum);
    });
    std::cout << best << '\n';
}
