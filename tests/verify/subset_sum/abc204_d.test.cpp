// verification-helper: PROBLEM https://atcoder.jp/contests/abc204/tasks/abc204_d
#include "../../../Algorithm/SubsetSum.hpp"
#include <iostream>
#include <numeric>
#include <vector>

int main() {
    int n;
    std::cin >> n;
    std::vector<int> a(n);
    for (int& x : a) std::cin >> x;
    const int sum = std::accumulate(a.begin(), a.end(), 0);
    std::cout << sum - subset_sum_max(a, sum / 2) << '\n';
}
