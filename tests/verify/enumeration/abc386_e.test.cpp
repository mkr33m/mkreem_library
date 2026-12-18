// verification-helper: PROBLEM https://atcoder.jp/contests/abc386/tasks/abc386_e
#include <algorithm>
#include <iostream>
#include <vector>
#include "../../../Algorithm/combinatorial_enumeration.hpp"

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n, k;
    std::cin >> n >> k;
    std::vector<long long> a(n);
    for (auto& x : a) std::cin >> x;
    long long value = 0, best = 0;
    if (k > n - k) {
        for (auto x : a) value ^= x;
        k = n - k;
    }
    for_each_combination_gray(n, k, [&](const auto& chosen, int out, int in) {
        if (out == -1) {
            for (int i : chosen) value ^= a[i];
        } else {
            value ^= a[out] ^ a[in];
        }
        best = std::max(best, value);
    });
    std::cout << best << '\n';
}
