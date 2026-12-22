// verification-helper: PROBLEM https://judge.yosupo.jp/problem/point_add_rectangle_sum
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

    // 追加予定の点も入力順に重み 0 で登録しておく。同じ座標でも別の点として扱う。
    struct Query {
        int type, x, y, w, r, u;
    };
    std::vector<Query> queries(q);
    points.reserve(n + q);
    for (auto& t : queries) {
        std::cin >> t.type >> t.x >> t.y;
        if (t.type == 0) {
            std::cin >> t.w;
            points.emplace_back(t.x, t.y, 0);
        } else {
            std::cin >> t.r >> t.u;
        }
    }

    RectangleSum<int, long long, true> rs(points);
    int next = n;
    for (const auto& t : queries) {
        if (t.type == 0) rs.add(next++, t.w);
        else std::cout << rs.sum(t.x, t.y, t.r, t.u) << '\n';
    }
}
