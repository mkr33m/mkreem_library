// verification-helper: PROBLEM https://atcoder.jp/contests/abc250/tasks/abc250_e
#include <iostream>
#include <vector>
#include "../../../Others/ZobristHash.hpp"

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n;
    std::cin >> n;
    std::vector<int> a(n), b(n);
    for (int& x : a) std::cin >> x;
    for (int& x : b) std::cin >> x;

    ZobristContext<int> ctx(a, b);
    const auto pa = ctx.hash_pref_xor(a);
    const auto pb = ctx.hash_pref_xor(b);
    int q;
    std::cin >> q;
    while (q--) {
        int x, y;
        std::cin >> x >> y;
        std::cout << (pa[x] == pb[y] ? "Yes\n" : "No\n");
    }
}
