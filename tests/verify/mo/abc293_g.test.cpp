// verification-helper: PROBLEM https://atcoder.jp/contests/abc293/tasks/abc293_g
#include <iostream>
#include <vector>
#include "../../../Algorithm/Mo.hpp"

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n, q;
    std::cin >> n >> q;
    std::vector<int> a(n);
    for (int& x : a) std::cin >> x;
    std::vector<long long> freq(200001);
    long long triples = 0;
    Mo mo(n, [&](int i) {
        auto k = freq[a[i]]++;
        triples += k * (k - 1) / 2;
    }, [&](int i) {
        auto k = --freq[a[i]];
        triples -= k * (k - 1) / 2;
    });
    mo.reserve(q);
    while (q--) {
        int l, r;
        std::cin >> l >> r;
        mo.add_query(l - 1, r);
    }
    for (auto x : mo.solve_all([&] { return triples; })) std::cout << x << '\n';
}
