// verification-helper: PROBLEM https://judge.yosupo.jp/problem/exp_of_set_power_series
#include "../../../Math/set_power_series.hpp"
#include "../../../Math/ModInt.hpp"
#include <iostream>
#include <vector>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    using mint = ModInt998244353;
    int n;
    std::cin >> n;
    const int size = 1 << n;
    std::vector<mint> a(size);
    for (int i = 0, x; i < size; ++i) {
        std::cin >> x;
        a[i] = x;
    }
    auto c = set_power_series_exp(a);
    for (int i = 0; i < size; ++i)
        std::cout << c[i].val() << (i + 1 == size ? '\n' : ' ');
}
