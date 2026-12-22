// verification-helper: PROBLEM https://atcoder.jp/contests/abc256/tasks/abc256_d
#include <iostream>
#include "../../../DataStructure/RangeSet.hpp"

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n;
    std::cin >> n;
    RangeSet<int> ranges;
    while (n--) {
        int l, r;
        std::cin >> l >> r;
        ranges.insert(l, r);
    }
    for (auto [l, r] : ranges) std::cout << l << ' ' << r << '\n';
}
