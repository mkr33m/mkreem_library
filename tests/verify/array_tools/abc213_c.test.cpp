// verification-helper: PROBLEM https://atcoder.jp/contests/abc213/tasks/abc213_c
#include <algorithm>
#include <iostream>
#include <vector>
#include "../../../Algorithm/Compression.hpp"

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int h, w, n;
    std::cin >> h >> w >> n;
    std::vector<int> r(n), c(n);
    for (int i = 0; i < n; ++i) std::cin >> r[i] >> c[i];
    auto x = compress(r), y = compress(c);
    for (int i = 0; i < n; ++i) std::cout << x[i] + 1 << ' ' << y[i] + 1 << '\n';
}
