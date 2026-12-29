// verification-helper: PROBLEM https://judge.yosupo.jp/problem/min_plus_convolution_convex_convex
#include "../../../DataStructure/SlopeTrick.hpp"
#include <iostream>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n, m;
    std::cin >> n >> m;
    using Function = SlopeTrick<int, long long>;
    Function f, g;
    auto read = [](Function& h, int len) {
        h.reserve(len - 1);
        int first;
        std::cin >> first;
        int prev = first;
        for (int i = 1; i < len; ++i) {
            int x;
            std::cin >> x;
            h.add_x_minus_a(x - prev);
            prev = x;
        }
        return first;
    };
    long long base = read(f, n);
    base += read(g, m);
    // 凸列の畳み込みの差分は両列の差分を昇順に併合したもの。
    // (u-x)+ を加えて左側を捨てると最小差分 d が u に置き換わり、
    // 最小値が u-d 増える。各列の右側は優先順に並ぶので全体で償却線形。
    constexpr long long u = 1'000'000'000;
    std::cout << base;
    for (int k = 1; k <= n + m - 2; ++k) {
        auto& h = f.argmin().second.value_or(u + 1) <= g.argmin().second.value_or(u + 1) ? f : g;
        h.add_a_minus_x(u);
        h.suffix_min();
        std::cout << ' ' << base + k * u - f.min_value() - g.min_value();
    }
    std::cout << '\n';
}
