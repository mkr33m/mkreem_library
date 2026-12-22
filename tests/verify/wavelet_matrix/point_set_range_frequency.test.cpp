// verification-helper: PROBLEM https://judge.yosupo.jp/problem/point_set_range_frequency
#include <iostream>
#include <vector>
#include "../../../DataStructure/DynamicWaveletMatrix.hpp"

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n, q;
    std::cin >> n >> q;
    std::vector<int> a(n);
    for (int& x : a) std::cin >> x;
    DynamicWaveletMatrix<int> wm(a);
    while (q--) {
        int type;
        std::cin >> type;
        if (type == 0) {
            int i, x;
            std::cin >> i >> x;
            wm.set(i, x);
        } else {
            int l, r, x;
            std::cin >> l >> r >> x;
            std::cout << wm.count(l, r, x) << '\n';
        }
    }
}
