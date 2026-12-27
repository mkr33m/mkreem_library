// verification-helper: PROBLEM https://judge.yosupo.jp/problem/rational_approximation
#include "../../../Math/SternBrocot.hpp"
#include <iostream>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int t;
    std::cin >> t;
    while (t--) {
        int n, x, y;
        std::cin >> n >> x >> y;
        auto [l, r] = SternBrocot<int>::approximate(x, y, n);
        std::cout << l.num() << ' ' << l.den() << ' ' << r.num() << ' ' << r.den() << '\n';
    }
}
