// verification-helper: PROBLEM https://atcoder.jp/contests/abc006/tasks/abc006_4
#include <iostream>
#include <vector>
#include "../../../Algorithm/OnlineLIS.hpp"

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n;
    std::cin >> n;
    OnlineLIS<int> lis;
    for (int i = 0; i < n; ++i) {
        int x;
        std::cin >> x;
        lis.push(x);
    }
    std::cout << n - lis.length() << '\n';
}
