// verification-helper: PROBLEM https://judge.yosupo.jp/problem/point_add_rectangle_sum
#include <iostream>
#include "../../../DataStructure/DynamicSegtree2D.hpp"

using ll = long long;
ll sum(ll a, ll b) { return a + b; }
ll zero() { return 0; }

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n, q;
    std::cin >> n >> q;
    DynamicSegtree2D<ll, sum, zero, int> seg(1000000001, 1000000001);
    auto add = [&] {
        int x, y, w;
        std::cin >> x >> y >> w;
        seg.add(x, y, w);
    };
    while (n--) add();
    while (q--) {
        int t;
        std::cin >> t;
        if (t == 0) add();
        else {
            int l, d, r, u;
            std::cin >> l >> d >> r >> u;
            std::cout << seg.prod(l, r, d, u) << '\n';
        }
    }
}
