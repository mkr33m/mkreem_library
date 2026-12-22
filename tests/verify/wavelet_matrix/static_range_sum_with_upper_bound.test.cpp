// verification-helper: PROBLEM https://judge.yosupo.jp/problem/static_range_sum_with_upper_bound
#include <iostream>
#include <vector>
#include "../../../DataStructure/WaveletMatrixSum.hpp"

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n, q;
    std::cin >> n >> q;
    std::vector<int> a(n);
    for (int& x : a) std::cin >> x;
    WaveletMatrixSum<int> wm(a);
    while (q--) {
        int l, r, x;
        std::cin >> l >> r >> x;
        auto [count, sum] = wm.count_sum_le(l, r, x);
        std::cout << count << ' ' << sum << '\n';
    }
}
