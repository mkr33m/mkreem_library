// verification-helper: PROBLEM https://atcoder.jp/contests/abc380/tasks/abc380_e
#include "../../../DataStructure/RangeMap.hpp"
#include <iostream>
#include <numeric>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n, q;
    std::cin >> n >> q;
    std::vector<int> colors(n);
    std::iota(colors.begin(), colors.end(), 1);
    RangeMap<int, int> ranges(colors);
    while (q--) {
        int type, x;
        std::cin >> type >> x;
        if (type == 1) {
            int color;
            std::cin >> color;
            auto s = ranges.interval(x - 1);
            ranges.assign(s.l, s.r, color);
        } else {
            std::cout << ranges.count(x) << '\n';
        }
    }
}
