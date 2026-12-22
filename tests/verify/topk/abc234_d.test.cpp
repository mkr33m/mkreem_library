// verification-helper: PROBLEM https://atcoder.jp/contests/abc234/tasks/abc234_d
#include <iostream>
#include "../../../DataStructure/TopkSumStructure.hpp"

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n, k;
    std::cin >> n >> k;
    StaticMaxTopkSum<int, long long> st(k);
    st.reserve(k);
    for (int i = 0; i < n; ++i) {
        int x;
        std::cin >> x;
        st.insert(x);
        if (st.full()) std::cout << st.kth() << '\n';
    }
}
