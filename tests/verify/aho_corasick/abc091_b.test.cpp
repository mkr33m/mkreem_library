// verification-helper: PROBLEM https://atcoder.jp/contests/abc091/tasks/abc091_b
#include "../../../String/DynamicAhoCorasick.hpp"
#include <algorithm>
#include <iostream>

int main() {
    DynamicAhoCorasick<27, 'a'> ac;
    int n, m;
    std::cin >> n;
    std::vector<std::string> blue(n);
    // 英小文字の直後の文字を両端に付けて完全一致に限定する。
    for (auto& s : blue) {
        std::cin >> s;
        ac.add("{" + s + "{");
    }
    std::cin >> m;
    while (m--) {
        std::string s;
        std::cin >> s;
        for (int i = 0; i < n; ++i) if (blue[i] == s && ac.erase(i)) break;
    }
    long long ans = 0;
    for (const auto& s : blue) ans = std::max(ans, ac.count("{" + s + "{"));
    std::cout << ans << '\n';
}
