// verification-helper: PROBLEM https://atcoder.jp/contests/abc255/tasks/abc255_d
#include "../../../DataStructure/TopkSumStructure.hpp"
#include <iostream>
#include <vector>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    int n, q;
    std::cin >> n >> q;
    std::vector<int> a(n);
    for (int& x : a) std::cin >> x;
    CompressedTopkSum<int, long long> data(a);
    for (int x : a) data.insert(x);
    while (q--) {
        int x;
        std::cin >> x;
        std::cout << data.abs_sum(x) << '\n';
    }
}
