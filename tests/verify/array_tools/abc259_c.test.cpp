// verification-helper: PROBLEM https://atcoder.jp/contests/abc259/tasks/abc259_c
#include <algorithm>
#include <iostream>
#include <vector>
#include "../../../Algorithm/RunLengthEncoding.hpp"

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    std::string s, t;
    std::cin >> s >> t;
    auto a = run_length_encode(s), b = run_length_encode(t);
    bool ok = a.size() == b.size();
    for (std::size_t i = 0; ok && i < a.size(); ++i) {
        auto [x, u] = a[i];
        auto [y, v] = b[i];
        ok = x == y && (u == v || (2 <= u && u < v));
    }
    std::cout << (ok ? "Yes" : "No") << '\n';
}
