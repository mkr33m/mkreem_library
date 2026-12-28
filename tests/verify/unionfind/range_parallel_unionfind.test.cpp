// verification-helper: PROBLEM https://judge.yosupo.jp/problem/range_parallel_unionfind
#include "../../../Math/ModInt.hpp"
#include <iostream>
#include <utility>
#include <vector>
#include "../../../DataStructure/UF_ComponentSum.hpp"
#include "../../../DataStructure/UnionFind.hpp"

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    using Mint = ModInt998244353;
    int n, q;
    std::cin >> n >> q;
    std::vector<Mint> x(n);
    for (auto& value : x) {
        int t;
        std::cin >> t;
        value = t;
    }
    UF_ComponentSum uf(std::move(x));
    Mint ans = 0;

    // 長さ 2^d の区間を始点で管理し、初めて結ぶときだけ両半分へ伝える。
    std::vector<UnionFind> blocks(1);
    for (int len = 2; len <= n; len *= 2) blocks.emplace_back(n - len + 1);
    auto join = [&](auto&& self, int d, int a, int b) -> void {
        if (d == 0) {
            uf.merge_with(a, b, [&](Mint left, Mint right) { ans += left * right; });
            return;
        }
        if (!blocks[d].unite(a, b)) return;
        int half = 1 << (d - 1);
        self(self, d - 1, a, b);
        self(self, d - 1, a + half, b + half);
    };
    while (q--) {
        int k, a, b;
        std::cin >> k >> a >> b;
        if (k > 0) {
            int d = 0;
            while ((2 << d) <= k) ++d;
            int offset = k - (1 << d);
            join(join, d, a, b);
            if (offset) join(join, d, a + offset, b + offset);
        }
        std::cout << ans.val() << '\n';
    }
}
