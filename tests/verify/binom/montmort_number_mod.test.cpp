// verification-helper: PROBLEM https://judge.yosupo.jp/problem/montmort_number_mod
#include <algorithm>
#include <iostream>
#include "../../../Math/BinomMod_ll.hpp"

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n, m;
    std::cin >> n >> m;
    const BinomModLL c(0, std::max(2, m));
    for (int i = 1; i <= n; ++i)
        std::cout << (m == 1 ? 0 : c.derangement(i)) << (i == n ? '\n' : ' ');
}
