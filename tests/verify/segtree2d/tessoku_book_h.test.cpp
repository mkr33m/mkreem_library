// verification-helper: PROBLEM https://atcoder.jp/contests/tessoku-book/tasks/tessoku_book_h
#include <iostream>
#include "../../../DataStructure/RectangleAddSum2D.hpp"

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int h, w;
    std::cin >> h >> w;
    RectangleAddSum2D<> grid(h, w, [](int, int) {
        int x;
        std::cin >> x;
        return x;
    });
    int q;
    std::cin >> q;
    while (q--) {
        int a, b, c, d;
        std::cin >> a >> b >> c >> d;
        std::cout << grid.sum(GridRect::from_1based(a, b, c, d)) << '\n';
    }
}
