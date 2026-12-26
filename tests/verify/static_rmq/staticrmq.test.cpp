// verification-helper: PROBLEM https://judge.yosupo.jp/problem/staticrmq
#include "../../../DataStructure/StaticRMQ.hpp"
#include <iostream>
#include <utility>
#include <vector>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n, q;
    if (!(std::cin >> n >> q)) return 0;
    std::vector<int> a(n);
    for (int& x : a) std::cin >> x;
    StaticRMQ<int> rmq(std::move(a));
    while (q--) {
        int l, r;
        std::cin >> l >> r;
        std::cout << rmq.prod(l, r) << '\n';
    }
}
