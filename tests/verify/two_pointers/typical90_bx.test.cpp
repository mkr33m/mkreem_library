// verification-helper: PROBLEM https://atcoder.jp/contests/typical90/tasks/typical90_bx
#include "../../../Algorithm/TwoPointers.hpp"
#include <iostream>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n;
    std::cin >> n;
    std::vector<long long> a(n);
    long long total = 0;
    for (auto& x : a) {
        std::cin >> x;
        total += x;
    }
    auto at_most = [&](long long upper) {
        long long sum = 0;
        return count_subarrays(n, [&](int i) { return sum + a[i] <= upper; },
            [&](int i) { sum += a[i]; }, [&](int i) { sum -= a[i]; }, true);
    };
    bool found = total % 10 == 0 && at_most(total / 10) > at_most(total / 10 - 1);
    std::cout << (found ? "Yes" : "No") << '\n';
}
