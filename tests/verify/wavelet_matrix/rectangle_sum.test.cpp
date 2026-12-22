// verification-helper: PROBLEM https://judge.yosupo.jp/problem/rectangle_sum
#include <iostream>
#include <tuple>
#include <vector>
#include "../../../DataStructure/WaveletMatrixSum.hpp"

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n, q;
    std::cin >> n >> q;
    std::vector<std::tuple<int, int, long long>> points(n);
    for (auto& [x, y, w] : points) std::cin >> x >> y >> w;
    RectangleSum<int> rs(points);
    while (q--) {
        int l, d, r, u;
        std::cin >> l >> d >> r >> u;
        std::cout << rs.sum(l, d, r, u) << '\n';
    }
}
