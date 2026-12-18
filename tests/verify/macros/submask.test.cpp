// verification-helper: PROBLEM https://atcoder.jp/contests/abc269/tasks/abc269_c
#include "../../../Others/macros.hpp"
#include <iostream>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    ll n;
    std::cin >> n;
    // 補集合を出力すると昇順になる。
    for_each_subset(n, [&](ll s) { std::cout << (n ^ s) << '\n'; });
}
