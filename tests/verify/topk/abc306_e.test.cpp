// verification-helper: PROBLEM https://atcoder.jp/contests/abc306/tasks/abc306_e
#include <iostream>
#include "../../../DataStructure/TopkSumStructure.hpp"

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n, k, q;
    std::cin >> n >> k >> q;
    IndexedMaxTopkSum<int, long long> st(n, k);
    while (q--) {
        int i, x;
        std::cin >> i >> x;
        st.set(i - 1, x);
        std::cout << st.sum() << '\n';
    }
}
