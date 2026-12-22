// verification-helper: PROBLEM https://atcoder.jp/contests/abc132/tasks/abc132_f
#include <iostream>
#include <vector>
#include "../../../Math/quotient_range.hpp"

int main() {
    constexpr ll mod = 1000000007;
    ll n;
    int k;
    std::cin >> n >> k;
    QuotientTable qt(n);
    qt.cache();
    const int m = static_cast<int>(qt.size());
    // pref[i] は末尾が先頭 i 区間に入る列の個数。
    std::vector<ll> pref(m + 1), next(m + 1);
    for (int i = 0; i < m; ++i) {
        pref[i + 1] = (pref[i] + qt.width(i)) % mod;
    }
    for (int len = 2; len <= k; ++len) {
        for (int i = 0; i < m; ++i) {
            // 第 i 区間の末尾に対して、直前に置けるのは先頭 m-i 区間。
            next[i + 1] = (next[i] + qt.width(i) * pref[m - i]) % mod;
        }
        pref.swap(next);
    }
    std::cout << pref[m] << '\n';
}
