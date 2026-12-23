// verification-helper: PROBLEM https://atcoder.jp/contests/abc386/tasks/abc386_f
#include "../../../String/EditDistance.hpp"
#include <iostream>
#include <string>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int k;
    std::string s, t;
    std::cin >> k >> s >> t;
    std::cout << (edit_distance_bounded(s, t, k) <= k ? "Yes" : "No") << '\n';
}
