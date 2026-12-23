// verification-helper: PROBLEM https://atcoder.jp/contests/abc283/tasks/abc283_g
#include "../../../Math/XorBasis.hpp"
#include <iostream>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n;
    unsigned long long l, r;
    std::cin >> n >> l >> r;
    XorBasis<> basis;
    while (n--) {
        unsigned long long x;
        std::cin >> x;
        basis.insert(x);
    }
    for (auto k = l; k <= r; ++k) {
        std::cout << basis.kth_smallest(k - 1) << (k == r ? '\n' : ' ');
    }
}
