// verification-helper: PROBLEM https://judge.yosupo.jp/problem/static_range_frequency
#include <iostream>
#include <tuple>
#include <vector>
#include "../../../DataStructure/WaveletMatrix.hpp"

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n, q;
    std::cin >> n >> q;
    std::vector<int> a(n);
    for (int& x : a) std::cin >> x;
    WaveletMatrix<int> wm(a);
    std::vector<std::tuple<int, int, int>> queries(q);
    for (auto& [l, r, x] : queries) std::cin >> l >> r >> x;
    for (int count : wm.count_batch(queries)) std::cout << count << '\n';
}
