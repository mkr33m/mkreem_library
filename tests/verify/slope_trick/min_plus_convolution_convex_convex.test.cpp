// verification-helper: PROBLEM https://judge.yosupo.jp/problem/min_plus_convolution_convex_convex
#include "../../../DataStructure/SlopeTrick.hpp"
#include <iostream>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n, m;
    std::cin >> n >> m;
    const int count = n + m - 2;
    SlopeTrick<> f;
    f.reserve(count);
    auto read = [&](int len) {
        long long first;
        std::cin >> first;
        long long prev = first;
        for (int i = 1; i < len; ++i) {
            long long x;
            std::cin >> x;
            f.add_x_minus_a(x - prev);
            prev = x;
        }
        return first;
    };
    long long base = read(n);
    base += read(m);
    // 凸列の畳み込みの差分は両列の差分を昇順に併合したもの。
    // (u-x)+ を加えるたび、最小値が u - 残りの最小差分 だけ増える。
    constexpr long long u = 1'000'000'000;
    std::cout << base;
    for (int k = 1; k <= count; ++k) {
        f.add_a_minus_x(u);
        f.suffix_min();
        std::cout << ' ' << base + k * u - f.min_value();
    }
    std::cout << '\n';
}
