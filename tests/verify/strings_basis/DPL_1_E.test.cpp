// verification-helper: PROBLEM https://judge.u-aizu.ac.jp/onlinejudge/description.jsp?id=DPL_1_E
#include "../../../String/EditDistance.hpp"
#include <iostream>
#include <string>

int main() {
    std::string s, t;
    std::cin >> s >> t;
    std::cout << edit_distance(s, t) << '\n';
}
