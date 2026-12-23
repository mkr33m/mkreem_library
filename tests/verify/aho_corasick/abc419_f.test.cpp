// verification-helper: PROBLEM https://atcoder.jp/contests/abc419/tasks/abc419_f
#include "../../../String/AhoCorasick.hpp"
#include <iostream>

int main() {
    int n, length;
    std::cin >> n >> length;
    AhoCorasick<26, 'a'> ac(n);
    ac.read();
    std::cout << ac.count_containing_all(length) << '\n';
}
