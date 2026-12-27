// verification-helper: PROBLEM https://atcoder.jp/contests/abc308/tasks/abc308_c
#include "../../../Math/FractionCompare.hpp"
#include <iostream>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n;
    std::cin >> n;
    std::vector<std::pair<int, int>> rates(n);
    for (auto& [a, b] : rates) {
        std::cin >> a >> b;
        b += a;
    }
    auto order = fraction_argsort(rates, true);
    for (int i = 0; i < n; ++i) std::cout << order[i] + 1 << (i + 1 == n ? '\n' : ' ');
}
