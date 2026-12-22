// verification-helper: PROBLEM https://atcoder.jp/contests/typical90/tasks/typical90_ab
#include <iostream>
#include <vector>
#include "../../../DataStructure/DualSegtree2D.hpp"

int sum(int a, int b) { return a + b; }
int zero() { return 0; }

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n;
    std::cin >> n;
    DualSegtree2D<int, sum, zero> grid(1000, 1000);
    for (int i = 0; i < n; ++i) {
        int l, d, r, u;
        std::cin >> l >> d >> r >> u;
        grid.apply(l, r, d, u, 1);
    }
    std::vector<int> area(n + 1);
    for (const auto& row : grid.materialize())
        for (int x : row) ++area[x];
    for (int k = 1; k <= n; ++k) std::cout << area[k] << '\n';
}
