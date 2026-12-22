// verification-helper: PROBLEM https://judge.u-aizu.ac.jp/onlinejudge/description.jsp?id=ALDS1_14_B
#include "../../../String/MP.hpp"
#include <iostream>
#include <string>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    std::string text, pattern;
    std::cin >> text >> pattern;
    KMP mp(std::move(pattern));
    mp.prepare_search();
    mp.for_each_match(text, [](int i) { std::cout << i << '\n'; });
}
