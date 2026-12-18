// verification-helper: PROBLEM https://atcoder.jp/contests/abc367/tasks/abc367_c
#include <iostream>
#include <numeric>
#include <vector>
#include "../../../Algorithm/combinatorial_enumeration.hpp"

int main() {
    int n, k;
    std::cin >> n >> k;
    std::vector<int> sizes(n);
    for (int& x : sizes) std::cin >> x;
    bool printed = false;
    for_each_cartesian_product(sizes, [&](const auto& a) {
        if (std::accumulate(a.begin(), a.end(), n) % k) return;
        printed = true;
        for (int i = 0; i < n; ++i) std::cout << a[i] + 1 << (i + 1 == n ? '\n' : ' ');
    });
    // 解がないサンプルの出力は改行だけの 1 行。
    if (!printed) std::cout << '\n';
}
