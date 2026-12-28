// verification-helper: PROBLEM https://atcoder.jp/contests/abl/tasks/abl_e
#include "../../../DataStructure/LazySegtree.hpp"
#include "../../../Others/FastIO.hpp"
#include "../../../Math/ModInt.hpp"
#include <vector>

using Mint = ModInt998244353;

struct ReplaceDigits {
    struct S { Mint value, power; };
    using F = int;
    inline static std::vector<Mint> ones;

    // power はその区間の桁数を k としたときの 10^k。
    static S op(S x, S y) { return {x.value * y.power + y.value, x.power * y.power}; }
    static S e() { return {0, 1}; }
    static S mapping(F d, S x, int len) { return {ones[len] * d, x.power}; }
    static F composition(F d, F) { return d; }
};

int main() {
    FastIO io;
    int n, q;
    if (!io.read(n, q)) return 1;
    auto& ones = ReplaceDigits::ones;
    ones.resize(n + 1);
    for (int i = 0; i < n; ++i) ones[i + 1] = ones[i] * 10 + 1;
    LazySegtreeFor<ReplaceDigits> seg(n, {1, 10});
    while (q--) {
        int l, r, d;
        if (!io.read(l, r, d)) return 1;
        seg.apply(l - 1, r, d);
        io.write(seg.all_prod().value.val());
    }
}
