// verification-helper: PROBLEM https://atcoder.jp/contests/abc228/tasks/abc228_f
#include <algorithm>
#include <iostream>
#include "../../../DataStructure/PrefixSum2D.hpp"
#include "../../../DataStructure/Segtree2D.hpp"

using ll = long long;
ll maximum(ll a, ll b) { return std::max(a, b); }
ll zero() { return 0; }

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int h, w, a, b, c, d;
    std::cin >> h >> w >> a >> b >> c >> d;
    c = std::min(a, c);
    d = std::min(b, d);
    auto sum = PrefixSum2D<ll>::read(h, w);
    Segtree2D<ll, maximum, zero> white(h - c + 1, w - d + 1, [&](int i, int j) {
        return sum.sum(i, i + c, j, j + d);
    });
    ll ans = 0;
    for (int i = 0; i + a <= h; ++i) {
        for (int j = 0; j + b <= w; ++j) {
            auto best = white.prod(i, i + a - c + 1, j, j + b - d + 1);
            ans = std::max(ans, sum.sum(i, i + a, j, j + b) - best);
        }
    }
    std::cout << ans << '\n';
}
