// verification-helper: PROBLEM https://atcoder.jp/contests/dp/tasks/dp_z
#include "../../../DataStructure/ConvexHullTrick.hpp"
#include <iostream>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n;
    long long c;
    std::cin >> n >> c;
    ConvexHullTrick<long long> cht;
    long long dp = 0;
    for (int i = 0; i < n; ++i) {
        long long h;
        std::cin >> h;
        if (i) dp = static_cast<long long>(cht.query_increasing(h)->first + h * h + c);
        cht.add_line(-2 * h, dp + h * h);
    }
    std::cout << dp << '\n';
}
