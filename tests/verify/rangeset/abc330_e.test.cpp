// verification-helper: PROBLEM https://atcoder.jp/contests/abc330/tasks/abc330_e
#include <iostream>
#include <vector>
#include "../../../DataStructure/RangeSet.hpp"

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n, q;
    std::cin >> n >> q;
    std::vector<int> a(n), freq(n + 1);
    RangeSet<int> values;
    for (int& x : a) {
        std::cin >> x;
        if (x <= n && ++freq[x] == 1) values.insert(x);
    }
    while (q--) {
        int i, x;
        std::cin >> i >> x;
        --i;
        if (a[i] <= n && --freq[a[i]] == 0) values.erase(a[i]);
        a[i] = x;
        if (x <= n && ++freq[x] == 1) values.insert(x);
        std::cout << values.mex() << '\n';
    }
}
