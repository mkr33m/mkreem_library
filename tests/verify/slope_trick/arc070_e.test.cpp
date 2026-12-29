// verification-helper: PROBLEM https://atcoder.jp/contests/arc070/tasks/arc070_c
#include "../../../DataStructure/SlopeTrick.hpp"
#include <iostream>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n;
    std::cin >> n;
    SlopeTrick<> f;
    f.reserve(n);
    long long prev_width = 0;
    for (int i = 0; i < n; ++i) {
        long long l, r;
        std::cin >> l >> r;
        // 現在の左端と直前の左端の差は [-現在の幅, 直前の幅]。
        if (i) f.shift(l - r, prev_width);
        f.add_abs(l);
        prev_width = r - l;
    }
    std::cout << f.min_value() << '\n';
}
