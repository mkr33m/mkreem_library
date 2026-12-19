// verification-helper: PROBLEM https://judge.yosupo.jp/problem/longest_increasing_subsequence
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
    auto idx = lis_indices(a);
    std::cout << idx.size() << '\n';
    for (int i = 0; i < int(idx.size()); ++i) std::cout << (i ? " " : "") << idx[i];
    std::cout << '\n';
}
