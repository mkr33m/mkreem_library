// verification-helper: PROBLEM https://atcoder.jp/contests/abc217/tasks/abc217_c
#include "../../../Algorithm/Permutation.hpp"
#include <iostream>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n;
    std::cin >> n;
    std::vector<int> p(n);
    for (auto& x : p) {
        std::cin >> x;
        --x;
    }
    auto q = inverse_permutation(p);
    for (int i = 0; i < n; ++i) std::cout << q[i] + 1 << (i + 1 == n ? '\n' : ' ');
}
