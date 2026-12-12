// verification-helper: PROBLEM https://atcoder.jp/contests/abc102/tasks/arc100_a
#include <algorithm>
#include <cassert>
#include <cstdlib>
#include <iostream>
#include <vector>
#include "../../../Algorithm/convex_search.hpp"
#include "../../../Algorithm/fibonacci_search.hpp"
#include "../../../Algorithm/ternary_search.hpp"

int main() {
    int n;
    std::cin >> n;
    std::vector<long long> a(n);
    for (int i = 0; i < n; ++i) {
        std::cin >> a[i];
        a[i] -= i + 1;
    }
    auto cost = [&](long long b) {
        long long ans = 0;
        for (auto x : a) ans += std::abs(x - b);
        return ans;
    };
    auto [lo, hi] = std::minmax_element(a.begin(), a.end());
    auto l = *lo, r = *hi + 1;
    auto best = fibonacci_search(l, r, cost);
    assert(ternary_search_int(l, r, cost) == best);
    assert(convex_search(l, r, cost) == best);
    auto range = argmin_range(l, r, cost);
    assert(range.first == best.first && cost(range.second - 1) == best.second);
    std::cout << best.second << '\n';
}
