// verification-helper: PROBLEM https://judge.yosupo.jp/problem/staticrmq
#include <algorithm>
#include <iostream>
#include <vector>
#include "../../../DataStructure/SparseTable.hpp"

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n, q;
    std::cin >> n >> q;
    std::vector<int> a(n);
    for (int& x : a) std::cin >> x;
    SparseTable<int> st(std::move(a));
    while (q--) {
        int l, r;
        std::cin >> l >> r;
        std::cout << st.prod(l, r) << '\n';
    }
}
