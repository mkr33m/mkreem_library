// verification-helper: PROBLEM https://atcoder.jp/contests/abc339/tasks/abc339_g
#include <iostream>
#include <vector>
#include "../../../DataStructure/WaveletMatrixSum.hpp"

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n, q;
    std::cin >> n;
    std::vector<int> a(n);
    for (int& x : a) std::cin >> x;
    WaveletMatrixSum<int> wm(a);
    std::cin >> q;
    long long ans = 0;
    while (q--) {
        long long alpha, beta, gamma;
        std::cin >> alpha >> beta >> gamma;
        int l = int(alpha ^ ans) - 1, r = int(beta ^ ans), x = int(gamma ^ ans);
        ans = wm.sum_le(l, r, x);
        std::cout << ans << '\n';
    }
}
