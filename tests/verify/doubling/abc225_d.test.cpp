// verification-helper: PROBLEM https://atcoder.jp/contests/abc225/tasks/abc225_d
#include <iostream>
#include <vector>
#include "../../../Graph/DynamicFunctionalGraph.hpp"

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n, q;
    std::cin >> n >> q;
    std::vector<int> isolated(n, -1);
    DynamicFunctionalGraph<> next(isolated), prev(isolated);
    while (q--) {
        int t, x;
        std::cin >> t >> x;
        --x;
        if (t == 3) {
            int head = prev.jump(x, prev.orbit_size(x) - 1);
            auto cars = next.get_orbit(head);
            std::cout << cars.size();
            for (int v : cars) std::cout << ' ' << v + 1;
            std::cout << '\n';
        } else {
            int y;
            std::cin >> y;
            --y;
            next.set_next(x, t == 1 ? y : -1);
            prev.set_next(y, t == 1 ? x : -1);
        }
    }
}
