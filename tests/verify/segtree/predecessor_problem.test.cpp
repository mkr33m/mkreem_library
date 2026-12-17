// verification-helper: PROBLEM https://judge.yosupo.jp/problem/predecessor_problem
#include <iostream>
#include <string>
#include <vector>
#include "../../../DataStructure/Segtree.hpp"

int unite(int x, int y) { return x | y; }
int zero() { return 0; }
bool vacant(int x) { return x == 0; }

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n, q;
    std::string t;
    std::cin >> n >> q >> t;
    std::vector<int> a(n);
    for (int i = 0; i < n; ++i) a[i] = t[i] - '0';
    Segtree<int, unite, zero> seg(a);
    while (q--) {
        int type, k;
        std::cin >> type >> k;
        if (type <= 1) seg.set(k, 1 - type);
        else if (type == 2) std::cout << seg.get(k) << '\n';
        else if (type == 3) {
            int r = seg.max_right<vacant>(k);
            std::cout << (r == n ? -1 : r) << '\n';
        } else {
            std::cout << seg.min_left<vacant>(k + 1) - 1 << '\n';
        }
    }
}
