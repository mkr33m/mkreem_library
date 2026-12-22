// verification-helper: PROBLEM https://atcoder.jp/contests/abc364/tasks/abc364_d
#include <iostream>
#include <vector>
#include "../../../DataStructure/WaveletMatrix.hpp"

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n, q;
    std::cin >> n >> q;
    std::vector<int> a(n);
    for (int& x : a) std::cin >> x;
    CompressedWaveletMatrix<int> wm(a);
    while (q--) {
        int b, k;
        std::cin >> b >> k;
        int lo = -1, hi = 200000000;
        while (hi - lo > 1) {
            int d = (lo + hi) / 2;
            if (wm.range_freq(0, n, b - d, b + d + 1) >= k) hi = d;
            else lo = d;
        }
        std::cout << hi << '\n';
    }
}
