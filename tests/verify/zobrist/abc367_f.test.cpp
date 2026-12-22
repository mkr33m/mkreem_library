// verification-helper: PROBLEM https://atcoder.jp/contests/abc367/tasks/abc367_f
#include <iostream>
#include <vector>
#include "../../../Others/ZobristHash.hpp"

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n, q;
    std::cin >> n >> q;
    std::vector<int> a(n), b(n);
    for (int& x : a) std::cin >> x;
    for (int& x : b) std::cin >> x;

    auto ctx = ZobristContext<int>::dense(n + 1);
    ZobristPrefix<int> pa(ctx, a), pb(ctx, b);
    while (q--) {
        int l, r, L, R;
        std::cin >> l >> r >> L >> R;
        std::cout << (pa.equal(l - 1, r, pb, L - 1, R) ? "Yes\n" : "No\n");
    }
}
