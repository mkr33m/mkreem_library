// verification-helper: PROBLEM https://atcoder.jp/contests/abc181/tasks/abc181_c
#include "../../../Geometry/geometry_integer.hpp"
#include <iostream>

int main() {
    int n;
    std::cin >> n;
    geom_int::Polygon p(n);
    for (auto& q : p) std::cin >> q.x >> q.y;
    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < i; ++j) {
            for (int k = 0; k < j; ++k) {
                if (geom_int::is_collinear(p[i], p[j], p[k])) {
                    std::cout << "Yes\n";
                    return 0;
                }
            }
        }
    }
    std::cout << "No\n";
}
