// verification-helper: PROBLEM https://atcoder.jp/contests/abc281/tasks/abc281_e
#include <iostream>
#include <vector>
#include "../../../DataStructure/WaveletMatrixSum.hpp"

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n, m, k;
    std::cin >> n >> m >> k;
    std::vector<int> a(n);
    for (int& x : a) std::cin >> x;
    WaveletMatrixSum<int> wm(a);
    for (int l = 0; l + m <= n; ++l) {
        if (l) std::cout << ' ';
        std::cout << wm.sum_smallest(l, l + m, k);
    }
    std::cout << '\n';
}
