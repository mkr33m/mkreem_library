// verification-helper: PROBLEM https://judge.u-aizu.ac.jp/onlinejudge/description.jsp?id=ALDS1_14_B
#include <iostream>
#include <string>

#include "../../../String/RollingHash.hpp"
#include "../../../String/DequeRollingHash.hpp"

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    std::string text, pattern;
    std::cin >> text >> pattern;
    const DoubleRollingHash needle(pattern);
    DoubleDequeRollingHash window;
    for (int i = 0; i < static_cast<int>(text.size()); ++i) {
        window.push_back(text[i]);
        if (window.size() > needle.size()) window.pop_front();
        if (window.value() == needle.value()) std::cout << i + 1 - needle.size() << '\n';
    }
}
