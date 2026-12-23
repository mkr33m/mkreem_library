// verification-helper: PROBLEM https://judge.yosupo.jp/problem/point_set_range_composite
#include "../../../DataStructure/CompressedSegtree.hpp"
#include <atcoder/modint>
#include <iostream>
#include <utility>
#include <vector>

using Mint = atcoder::modint998244353;
struct Affine { Mint a, b; };
Affine op(Affine f, Affine g) { return {g.a * f.a, g.a * f.b + g.b}; }
Affine e() { return {1, 0}; }
long long coord(int i) { return 1000000007LL * i - 100000000000000LL; }

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n, q;
    std::cin >> n >> q;
    std::vector<std::pair<long long, Affine>> initial;
    initial.reserve(n);
    for (int i = 0; i < n; ++i) {
        int a, b;
        std::cin >> a >> b;
        initial.emplace_back(coord(i), Affine{a, b});
    }
    CompressedSegtree<Affine, op, e> seg(std::move(initial));
    while (q--) {
        int type, i, a, b;
        std::cin >> type >> i >> a >> b;
        if (type == 0) seg.set(coord(i), {a, b});
        else {
            auto f = seg.prod(coord(i), coord(a) - 1);
            std::cout << (f.a * b + f.b).val() << '\n';
        }
    }
}
