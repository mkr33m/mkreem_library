// verification-helper: PROBLEM https://atcoder.jp/contests/typical90/tasks/typical90_bh
#include <iostream>
#include <vector>
#include "../../../Algorithm/LIS.hpp"

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n;
    std::cin >> n;
    std::vector<int> a(n);
    for (int& x : a) std::cin >> x;
    std::cout << bitonic_length(a) << '\n';
}
