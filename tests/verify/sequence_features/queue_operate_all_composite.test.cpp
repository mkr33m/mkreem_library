// verification-helper: PROBLEM https://judge.yosupo.jp/problem/queue_operate_all_composite
#include "../../../DataStructure/SWAG.hpp"
#include <atcoder/modint>
#include <iostream>

using Mint = atcoder::modint998244353;
struct Affine { Mint a, b; };
Affine op(Affine x, Affine y) { return {y.a * x.a, y.a * x.b + y.b}; }
Affine e() { return {1, 0}; }

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int q;
    std::cin >> q;
    SWAG<Affine, op, e> seq;
    seq.reserve(q);
    while (q--) {
        int type;
        std::cin >> type;
        if (type == 0) {
            int a, b;
            std::cin >> a >> b;
            seq.push({a, b});
        } else if (type == 1) seq.pop();
        else {
            int x;
            std::cin >> x;
            auto f = seq.prod();
            std::cout << (f.a * x + f.b).val() << '\n';
        }
    }
}
