// verification-helper: PROBLEM https://judge.yosupo.jp/problem/deque_operate_all_composite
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
    DequeAggregation<Affine, op, e> seq;
    seq.reserve(q);
    while (q--) {
        int type;
        std::cin >> type;
        if (type < 2) {
            int a, b;
            std::cin >> a >> b;
            if (type == 0) seq.push_front({a, b});
            else seq.push_back({a, b});
        } else if (type == 2) seq.pop_front();
        else if (type == 3) seq.pop_back();
        else {
            int x;
            std::cin >> x;
            auto f = seq.prod();
            std::cout << (f.a * x + f.b).val() << '\n';
        }
    }
}
