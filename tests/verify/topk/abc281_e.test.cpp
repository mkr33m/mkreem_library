// verification-helper: PROBLEM https://atcoder.jp/contests/abc281/tasks/abc281_e
#include <iostream>
#include <vector>
#include "../../../DataStructure/TopkSumStructure.hpp"

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n, m, k;
    std::cin >> n >> m >> k;
    std::vector<int> a(n);
    for (int& x : a) std::cin >> x;
    MinTopkSum<int, long long> st(std::vector<int>(a.begin(), a.begin() + m), k);
    std::cout << st.sum();
    for (int i = m; i < n; ++i) {
        st.replace(a[i - m], a[i]);
        std::cout << ' ' << st.sum();
    }
    std::cout << '\n';
}
