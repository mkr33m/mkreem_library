// verification-helper: PROBLEM https://atcoder.jp/contests/abc240/tasks/abc240_c
#include "../../../Algorithm/SubsetSum.hpp"
#include <algorithm>
#include <iostream>
#include <vector>

int main() {
    int n, target;
    std::cin >> n >> target;
    std::vector<int> diff(n);
    for (int& x : diff) {
        int a, b;
        std::cin >> a >> b;
        target -= std::min(a, b);
        x = std::max(a, b) - std::min(a, b);
    }
    if (target < 0 || !subset_sum_exists(diff, target)) {
        std::cout << "No\n";
        return 0;
    }
    for (int i : subset_sum_indices(diff, target)) target -= diff[i];
    std::cout << (target == 0 ? "Yes\n" : "No\n");
}
