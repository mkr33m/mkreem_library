// verification-helper: PROBLEM https://judge.yosupo.jp/problem/sort_points_by_argument
#include "../../../Math/FractionCompare.hpp"
#include "../../../Math/Fraction.hpp"
#include "../../../Others/FastIO.hpp"
#include <utility>
#include <vector>

int main() {
    FastIO io;
    int n;
    if (!io.read(n)) return 0;
    std::vector<std::pair<int, int>> points[2];
    for (int i = 0; i < n; ++i) {
        int x, y;
        io.read(x, y);
        points[y >= 0].emplace_back(x, y);
    }
    // 下半平面、上半平面の順。各半平面で -x/y は偏角に対して単調増加。
    // 原点は正の x 軸と同じ偏角なので、キーを -∞ にする。
    for (const auto& half : points) {
        std::vector<Fraction<int>> keys;
        keys.reserve(half.size());
        for (auto [x, y] : half) keys.emplace_back(x == 0 && y == 0 ? -1 : -x, y);
        for (int i : fraction_argsort(keys)) io.writeln(half[i].first, half[i].second);
    }
}
