// verification-helper: PROBLEM https://atcoder.jp/contests/abc398/tasks/abc398_f
#include "../../../String/MP.hpp"
#include <iostream>
#include <string>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    std::string s;
    std::cin >> s;
    std::cout << shortest_palindrome_append(s) << '\n';
}
