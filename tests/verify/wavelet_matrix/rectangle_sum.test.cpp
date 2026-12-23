// verification-helper: PROBLEM https://judge.yosupo.jp/problem/rectangle_sum
#include "fast_io.hpp"
#include <tuple>
#include <vector>
#include "../../../DataStructure/WaveletMatrixSum.hpp"

int main() {
    WaveletIO io;
    int n, q;
    io.read(n, q);
    std::vector<std::tuple<int, int, long long>> points(n);
    for (auto& [x, y, w] : points) io.read(x, y, w);
    RectangleSum<int> rs(points);
    std::vector<std::tuple<int, int, int, int>> queries(q);
    for (auto& [l, d, r, u] : queries) io.read(l, d, r, u);
    for (auto sum : rs.sum_batch(queries)) io.write(sum);
}
