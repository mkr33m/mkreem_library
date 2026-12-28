// verification-helper: PROBLEM https://judge.yosupo.jp/problem/queue_operate_all_composite
#include "../../../DataStructure/SWAG.hpp"
#include "../../../Others/Monoid.hpp"
#include "../../../Math/ModInt.hpp"
#include <iostream>

using Mint = ModInt998244353;
using Affine = monoid::Affine<Mint>;

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int q;
    std::cin >> q;
    SWAG<Affine, Affine::op, Affine::e> seq;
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
            std::cout << f(x).val() << '\n';
        }
    }
}
