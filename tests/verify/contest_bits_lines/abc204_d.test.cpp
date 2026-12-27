// verification-helper: PROBLEM https://atcoder.jp/contests/abc204/tasks/abc204_d
#include "../../../DataStructure/DynamicBitset.hpp"
#include <iostream>
#include <vector>

int main() {
    int n, sum = 0;
    std::cin >> n;
    std::vector<int> t(n);
    for (int& x : t) {
        std::cin >> x;
        sum += x;
    }
    DynamicBitset dp(sum / 2 + 1);
    dp.set(0);
    for (int x : t) dp.shift_or(x);
    std::cout << sum - dp.find_last() << '\n';
}
