// verification-helper: PROBLEM https://atcoder.jp/contests/abc277/tasks/abc277_d
#include "../../../DataStructure/UnionFindWithData.hpp"
#include <algorithm>
#include <iostream>
#include <numeric>
#include <vector>

struct Sum {
    using S = long long;
    static S e() { return 0; }
    static S op(S a, S b) { return a + b; }
};

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n, m;
    std::cin >> n >> m;
    std::vector<long long> a(n);
    for (auto& x : a) std::cin >> x;
    std::sort(a.begin(), a.end());
    UnionFindWithData<Sum> uf(a);
    for (int i = 1; i < n; ++i)
        if (a[i] - a[i - 1] <= 1) uf.merge(i - 1, i);
    if (a.back() == m - 1 && a.front() == 0) uf.merge(n - 1, 0);
    long long best = 0;
    for (int r : uf.roots()) best = std::max(best, uf.component_data(r));
    std::cout << std::accumulate(a.begin(), a.end(), 0LL) - best << '\n';
}
