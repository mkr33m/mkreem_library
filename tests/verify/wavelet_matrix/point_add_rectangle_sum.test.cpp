// verification-helper: PROBLEM https://judge.yosupo.jp/problem/point_add_rectangle_sum
#include "fast_io.hpp"
#include <tuple>
#include <vector>
#include "../../../DataStructure/WaveletMatrixSum.hpp"

int main() {
    WaveletIO io;
    int n, q;
    io.read(n, q);
    std::vector<std::tuple<int, int, long long>> points;
    points.reserve(n + q);
    points.resize(n);
    for (auto& [x, y, w] : points) io.read(x, y, w);

    // 追加予定の点も入力順に重み 0 で登録しておく。同じ座標でも別の点として扱う。
    struct Query {
        int type, x, y, w, r, u;
    };
    std::vector<Query> queries(q);
    for (auto& t : queries) {
        io.read(t.type, t.x, t.y);
        if (t.type == 0) {
            io.read(t.w);
            points.emplace_back(t.x, t.y, 0);
        } else {
            io.read(t.r, t.u);
        }
    }

    RectangleSum<int, long long, true> rs(points);
    int next = n;
    for (const auto& t : queries) {
        if (t.type == 0) rs.add(next++, t.w);
        else io.write(rs.sum(t.x, t.y, t.r, t.u));
    }
}
