// verification-helper: PROBLEM https://atcoder.jp/contests/abc190/tasks/abc190_f
#include <algorithm>
#include <iostream>
#include <vector>
#include "../../../Algorithm/Inversion.hpp"

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n;
    std::cin >> n;
    std::vector<int> a(n);
    for (int& x : a) std::cin >> x;
    for (auto x : rotation_inversions(a)) std::cout << x << '\n';
}
