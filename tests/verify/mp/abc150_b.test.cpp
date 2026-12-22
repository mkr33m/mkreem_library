// verification-helper: PROBLEM https://atcoder.jp/contests/abc150/tasks/abc150_b
#include "../../../String/KMPAutomaton.hpp"
#include <iostream>
#include <string>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n, state = 0, ans = 0;
    std::string s;
    std::cin >> n >> s;
    KMPAutomaton<26, 'A'> aut("ABC");
    for (char c : s) {
        state = aut.step(state, c);
        ans += aut.is_accept(state);
    }
    std::cout << ans << '\n';
}
