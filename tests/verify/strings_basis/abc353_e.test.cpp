// verification-helper: PROBLEM https://atcoder.jp/contests/abc353/tasks/abc353_e
#include "../../../String/Trie.hpp"
#include <iostream>
#include <string>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n;
    std::cin >> n;
    Trie<> trie(300000);
    long long ans = 0;
    while (n--) {
        std::string s;
        std::cin >> s;
        ans += trie.lcp_sum(s);
        trie.insert(s);
    }
    std::cout << ans << '\n';
}
