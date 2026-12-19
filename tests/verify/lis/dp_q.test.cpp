// verification-helper: PROBLEM https://atcoder.jp/contests/dp/tasks/dp_q
#include <iostream>
#include <vector>
#include "../../../Algorithm/LIS.hpp"

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n;
    std::cin >> n;
    std::vector<int> h(n), w(n);
    for (int& x : h) std::cin >> x;
    for (int& x : w) std::cin >> x;
    std::cout << weighted_lis(h, w).weight << '\n';
}
