// verification-helper: PROBLEM https://atcoder.jp/contests/arc117/tasks/arc117_c
#include <iostream>
#include <string>
#include "../../../Math/BinomMod_ll.hpp"

int main() {
    int n;
    std::string s, colors = "BWR";
    std::cin >> n >> s;
    const BinomModLL c(2, 3);
    long long ans = 0;
    for (int i = 0; i < n; ++i) ans += c.lucas(n - 1, i) * int(colors.find(s[i]));
    std::cout << colors[(n % 2 ? ans : 2 * ans) % 3] << '\n';
}
