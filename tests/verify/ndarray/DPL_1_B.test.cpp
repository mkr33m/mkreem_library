// verification-helper: PROBLEM https://judge.u-aizu.ac.jp/onlinejudge/description.jsp?id=DPL_1_B
#include <algorithm>
#include <iostream>

#include "../../../DataStructure/NDArray.hpp"

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n, capacity;
    std::cin >> n >> capacity;
    Array2D<int> dp(n + 1, capacity + 1, 0);
    for (int i = 0; i < n; ++i) {
        int value, weight;
        std::cin >> value >> weight;
        auto prev = dp.row(i), next = dp.row(i + 1);
        for (int w = 0; w <= capacity; ++w) {
            next[w] = prev[w];
            if (weight <= w) next[w] = std::max(next[w], prev[w - weight] + value);
        }
    }
    std::cout << dp(n, capacity) << '\n';
}
