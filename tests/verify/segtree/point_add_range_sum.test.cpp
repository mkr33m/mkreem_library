// verification-helper: PROBLEM https://judge.yosupo.jp/problem/point_add_range_sum
#include <iostream>
#include <vector>
#include "../../../DataStructure/Segtree.hpp"

using ll = long long;
ll sum(ll a, ll b) { return a + b; }
ll zero() { return 0; }

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n, q;
    std::cin >> n >> q;
    std::vector<ll> a(n);
    for (auto& x : a) std::cin >> x;
    Segtree<ll, sum, zero> seg(a);
    while (q--) {
        int t, l;
        ll r;
        std::cin >> t >> l >> r;
        if (t == 0) seg.add(l, r);
        else std::cout << seg.prod(l, int(r)) << '\n';
    }
}
