// verification-helper: PROBLEM https://judge.yosupo.jp/problem/zalgorithm
#include "../../../String/MP.hpp"
#include "../../../String/OnlineMP.hpp"
#include <iostream>
#include <string>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    std::string s;
    std::cin >> s;
    OnlineMP mp(s);
    const auto z = mp_to_z(mp.fail());
    for (int i = 0; i < mp.size(); ++i) std::cout << (i ? " " : "") << z[i];
    std::cout << '\n';
}
