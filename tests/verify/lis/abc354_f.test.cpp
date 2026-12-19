// verification-helper: PROBLEM https://atcoder.jp/contests/abc354/tasks/abc354_f
#include <iostream>
#include <vector>
#include "../../../Algorithm/LIS.hpp"

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int t;
    std::cin >> t;
    while (t--) {
        int n;
        std::cin >> n;
        std::vector<int> a(n);
        for (int& x : a) std::cin >> x;
        auto ok = lis_possible(a);
        std::cout << std::count(ok.begin(), ok.end(), true) << '\n';
        bool first = true;
        for (int i = 0; i < n; ++i) if (ok[i]) {
            std::cout << (first ? "" : " ") << i + 1;
            first = false;
        }
        std::cout << '\n';
    }
}
