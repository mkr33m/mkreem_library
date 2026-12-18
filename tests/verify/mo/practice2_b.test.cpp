// verification-helper: PROBLEM https://atcoder.jp/contests/practice2/tasks/practice2_b
#include <iostream>
#include <vector>
#include "../../../Algorithm/MoWithUpdates.hpp"

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n, q;
    std::cin >> n >> q;
    std::vector<long long> a(n);
    for (auto& x : a) std::cin >> x;
    long long sum = 0;
    MoWithUpdates mo(a, [&](int, long long x) { sum += x; },
                        [&](int, long long x) { sum -= x; });
    while (q--) {
        int t, l, r;
        std::cin >> t >> l >> r;
        if (t == 0) mo.add_update(l, a[l] += r);
        else mo.add_query(l, r);
    }
    for (auto x : mo.solve_all([&] { return sum; })) std::cout << x << '\n';
}
