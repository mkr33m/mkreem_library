// verification-helper: PROBLEM https://judge.yosupo.jp/problem/dynamic_sequence_range_affine_range_sum
#include "../../../DataStructure/ImplicitTreap.hpp"
#include "../../../Math/ModInt.hpp"
#include <iostream>
#include <vector>

using Mint = ModInt998244353;
struct Affine { Mint a, b; };
Mint add(Mint x, Mint y) { return x + y; }
Mint zero() { return 0; }
Mint mapping(Affine f, Mint x, int n) { return f.a * x + f.b * n; }
Affine composition(Affine f, Affine g) { return {f.a * g.a, f.a * g.b + f.b}; }
Affine id() { return {1, 0}; }

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n, q;
    std::cin >> n >> q;
    std::vector<Mint> a(n);
    for (auto& x : a) {
        int v;
        std::cin >> v;
        x = v;
    }
    ImplicitTreap<Mint, add, zero, Affine, mapping, composition, id, true> seq;
    seq.reserve(n + q);
    seq.insert(0, a);
    while (q--) {
        int type, l, r;
        std::cin >> type >> l;
        if (type == 1) {
            seq.erase(l);
            continue;
        }
        std::cin >> r;
        if (type == 0) seq.insert(l, Mint(r));
        else if (type == 2) seq.reverse(l, r);
        else if (type == 3) {
            int b, c;
            std::cin >> b >> c;
            seq.apply(l, r, {b, c});
        } else std::cout << seq.prod(l, r).val() << '\n';
    }
}
