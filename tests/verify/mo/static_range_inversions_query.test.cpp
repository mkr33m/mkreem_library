// verification-helper: PROBLEM https://judge.yosupo.jp/problem/static_range_inversions_query
#include "../../../Algorithm/Mo.hpp"
#include <iostream>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n, q;
    std::cin >> n >> q;
    std::vector<int> a(n);
    for (int& x : a) std::cin >> x;
    std::vector<std::pair<int, int>> queries(q);
    for (auto& [l, r] : queries) std::cin >> l >> r;
    for (auto x : mo_range_inversions(a, queries)) std::cout << x << '\n';
}
