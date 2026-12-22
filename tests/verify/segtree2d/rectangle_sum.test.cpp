// verification-helper: PROBLEM https://judge.yosupo.jp/problem/rectangle_sum
#include <iostream>
#include <tuple>
#include <utility>
#include <vector>
#include "../../../DataStructure/CompressedSegtree2D.hpp"

using ll = long long;
ll sum(ll a, ll b) { return a + b; }
ll zero() { return 0; }

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n, q;
    std::cin >> n >> q;
    std::vector<std::tuple<int, int, ll>> points(n);
    for (auto& [x, y, w] : points) std::cin >> x >> y >> w;
    CompressedSegtree2D<ll, sum, zero, int> seg(std::move(points));
    while (q--) {
        int l, d, r, u;
        std::cin >> l >> d >> r >> u;
        std::cout << seg.prod(l, r, d, u) << '\n';
    }
}
