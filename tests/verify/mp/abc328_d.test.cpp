// verification-helper: PROBLEM https://atcoder.jp/contests/abc328/tasks/abc328_d
#include "../../../String/RollbackMP.hpp"
#include <iostream>
#include <string>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    std::string s, result;
    std::cin >> s;
    // '@' は本文に出現しないので、最長 border が 3 なら末尾が ABC。
    RollbackMP<4, '@'> mp("ABC@");
    mp.reserve(int(s.size()) + 4);
    for (char c : s) {
        result.push_back(c);
        if (mp.push_back(c) == 3) {
            mp.rollback(mp.snapshot() - 3);
            result.resize(result.size() - 3);
        }
    }
    std::cout << result << '\n';
}
