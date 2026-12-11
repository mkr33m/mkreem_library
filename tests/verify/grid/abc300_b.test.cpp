// verification-helper: PROBLEM https://atcoder.jp/contests/abc300/tasks/abc300_b
#include "../../../String/LazyGrid.hpp"

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int h, w;
    std::cin >> h >> w;
    Grid<char> a(h, w), b(h, w);
    a.read();
    b.read();
    LazyGrid<char> shifted(std::move(a));
    for (int down = 0; down < h; ++down) {
        for (int right = 0; right < w; ++right) {
            if (shifted.materialize() == b) {
                std::cout << "Yes\n";
                return 0;
            }
            shifted.shift(0, 1);
        }
        shifted.shift(1, 0);
    }
    std::cout << "No\n";
}
