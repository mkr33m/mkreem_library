// verification-helper: PROBLEM https://judge.yosupo.jp/problem/point_add_rectangle_sum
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
    struct Query { int type, x, y, r_or_weight, u; };
    std::vector<Query> queries(q);
    for (auto& [type, x, y, r_or_weight, u] : queries) {
        std::cin >> type >> x >> y >> r_or_weight;
        if (type == 0) points.emplace_back(x, y, 0);
        else std::cin >> u;
    }

    CompressedSegtree2D<ll, sum, zero, int> seg(std::move(points));
    for (const auto& [type, x, y, r_or_weight, u] : queries) {
        if (type == 0) seg.add(x, y, r_or_weight);
        else std::cout << seg.prod(x, r_or_weight, y, u) << '\n';
    }
}
