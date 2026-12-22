// verification-helper: PROBLEM https://atcoder.jp/contests/abc127/tasks/abc127_f
#include <iostream>
#include "../../../DataStructure/TopkSumStructure.hpp"

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int q;
    std::cin >> q;
    MedianSum<int, long long> st;
    long long offset = 0;
    while (q--) {
        int type;
        std::cin >> type;
        if (type == 1) {
            int a, b;
            std::cin >> a >> b;
            st.insert(a);
            offset += b;
        } else {
            std::cout << st.median() << ' ' << st.abs_sum() + offset << '\n';
        }
    }
}
