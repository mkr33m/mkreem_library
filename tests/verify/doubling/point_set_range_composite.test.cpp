// verification-helper: PROBLEM https://judge.yosupo.jp/problem/point_set_range_composite
#include <iostream>
#include <numeric>
#include <vector>
#include "../../../Algorithm/DynamicDoubling.hpp"

constexpr int mod = 998244353;
struct Affine { long long a, b; };
Affine compose(Affine l, Affine r) {
    return {r.a * l.a % mod, (r.a * l.b + r.b) % mod};
}
Affine identity() { return {1, 0}; }

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n, q;
    std::cin >> n >> q;
    std::vector<Affine> a(n);
    for (auto& f : a) std::cin >> f.a >> f.b;
    std::vector<int> p(n);
    std::iota(p.begin(), p.end(), 1);
    p.back() = -1;
    DynamicDoubling<Affine, compose, identity> db(p, a);
    while (q--) {
        int t, x, y, z;
        std::cin >> t >> x >> y >> z;
        if (t == 0) {
            db.set_value(x, {y, z});
        } else {
            Affine f = db.prod(x, y - x);
            std::cout << (f.a * z + f.b) % mod << '\n';
        }
    }
}
