// verification-helper: PROBLEM https://atcoder.jp/contests/abc434/tasks/abc434_d
#include <iostream>
#include <vector>

#include "../../../DataStructure/Imos2D.hpp"
#include "../../../DataStructure/PrefixSum2D.hpp"

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n;
    std::cin >> n;
    Imos2D<int> imos(2000, 2000);
    std::vector<GridRect> clouds(n);
    for (auto& rect : clouds) {
        int u, d, l, r;
        std::cin >> u >> d >> l >> r;
        rect = GridRect::from_1based(u, l, d, r);
        imos.add(rect);
    }
    int clear = 0;
    const auto single = imos.to_prefix<int>([&](int covered) {
        if (covered == 0) ++clear;
        return covered == 1;
    });
    for (const auto& rect : clouds) std::cout << clear + single.sum(rect) << '\n';
}
