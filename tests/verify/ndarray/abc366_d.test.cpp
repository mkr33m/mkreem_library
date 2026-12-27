// verification-helper: PROBLEM https://atcoder.jp/contests/abc366/tasks/abc366_d
#include <iostream>

#include "../../../DataStructure/NDArray.hpp"

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n;
    std::cin >> n;
    Array3D<long long> sum(n + 1, n + 1, n + 1);
    for (int x = 1; x <= n; ++x) {
        for (int y = 1; y <= n; ++y) {
            long long line = 0;
            for (int z = 1; z <= n; ++z) {
                int a;
                std::cin >> a;
                line += a;
                sum(x, y, z) = line + sum(x - 1, y, z) + sum(x, y - 1, z) - sum(x - 1, y - 1, z);
            }
        }
    }
    int q;
    std::cin >> q;
    while (q--) {
        int a, b, c, d, e, f;
        std::cin >> a >> b >> c >> d >> e >> f;
        --a;
        --c;
        --e;
        auto slab = [&](int x, int y) { return sum(x, y, f) - sum(x, y, e); };
        std::cout << slab(b, d) - slab(b, c) - slab(a, d) + slab(a, c) << '\n';
    }
}
