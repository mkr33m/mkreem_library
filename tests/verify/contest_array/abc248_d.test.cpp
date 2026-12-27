// verification-helper: PROBLEM https://atcoder.jp/contests/abc248/tasks/abc248_d
#include "../../../Algorithm/Array.hpp"
#include <iostream>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n;
    std::cin >> n;
    std::vector<int> a(n);
    for (auto& x : a) std::cin >> x;
    auto [keys, groups] = occurrence_positions(a);
    int q;
    std::cin >> q;
    while (q--) {
        int l, r, x;
        std::cin >> l >> r >> x;
        auto it = std::lower_bound(keys.begin(), keys.end(), x);
        if (it == keys.end() || *it != x) {
            std::cout << 0 << '\n';
        } else {
            const auto& p = groups[it - keys.begin()];
            std::cout << std::lower_bound(p.begin(), p.end(), r)
                       - std::lower_bound(p.begin(), p.end(), l - 1) << '\n';
        }
    }
}
