// verification-helper: PROBLEM https://atcoder.jp/contests/abc141/tasks/abc141_e
#include "../../../String/BorderTree.hpp"
#include <iostream>
#include <string>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n, ans = 0;
    std::string s;
    std::cin >> n >> s;
    for (int l = 0; n - l >= 2 * (ans + 1); ++l) {
        BorderTree bt(std::string_view(s).substr(l));
        for (int len = n - l; len >= 2 * (ans + 1); --len)
            ans = std::max(ans, bt.max_border_leq(len, len / 2));
    }
    std::cout << ans << '\n';
}
