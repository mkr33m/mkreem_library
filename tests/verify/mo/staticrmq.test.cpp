// verification-helper: PROBLEM https://judge.yosupo.jp/problem/staticrmq
#include <iostream>
#include <vector>
#include "../../../Algorithm/RollbackMo.hpp"

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n, q;
    std::cin >> n >> q;
    std::vector<int> a(n);
    for (int& x : a) std::cin >> x;
    int minimum = std::numeric_limits<int>::max();
    RollbackMo mo(n, [&](int i) { minimum = std::min(minimum, a[i]); },
                     [&] { return minimum; }, [&](int x) { minimum = x; });
    mo.reserve(q);
    while (q--) {
        int l, r;
        std::cin >> l >> r;
        mo.add_query(l, r);
    }
    for (int x : mo.solve_all([&] { return minimum; })) std::cout << x << '\n';
}
