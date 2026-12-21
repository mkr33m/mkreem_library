// verification-helper: PROBLEM https://atcoder.jp/contests/abc362/tasks/abc362_g
#include "../../../String/SparseAhoCorasick.hpp"
#include <iostream>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    std::string s;
    int q;
    std::cin >> s >> q;
    SparseAhoCorasick<> ac(q);
    ac.read();
    for (long long x : ac.count_each(s)) std::cout << x << '\n';
}
