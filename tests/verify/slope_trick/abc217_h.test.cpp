// verification-helper: PROBLEM https://atcoder.jp/contests/abc217/tasks/abc217_h
#include "../../../DataStructure/SlopeTrick.hpp"
#include <iostream>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n;
    std::cin >> n;
    SlopeTrick<> f;
    f.reserve(2 * n);
    // 出発点をずらす利得は各攻撃につきずれの大きさ以下。
    for (int i = 0; i < n; ++i) f.add_abs(0);
    long long prev = 0;
    for (int i = 0; i < n; ++i) {
        long long t, d, x;
        std::cin >> t >> d >> x;
        f.shift(prev - t, t - prev);
        if (d == 0) f.add_a_minus_x(x);
        else f.add_x_minus_a(x);
        prev = t;
    }
    std::cout << f.min_value() << '\n';
}
