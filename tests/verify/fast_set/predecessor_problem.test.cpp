// verification-helper: PROBLEM https://judge.yosupo.jp/problem/predecessor_problem
#include <iostream>
#include <string>
#include "../../../DataStructure/FastSet.hpp"

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n, q;
    std::string initial;
    std::cin >> n >> q >> initial;
    FastSet values(n, [&](int i) { return initial[i] == '1'; });
    while (q--) {
        int type, k;
        std::cin >> type >> k;
        if (type == 0) values.insert(k);
        else if (type == 1) values.erase(k);
        else if (type == 2) std::cout << values.contains(k) << '\n';
        else if (type == 3) std::cout << values.next_ge(k).value_or(-1) << '\n';
        else std::cout << values.prev_le(k).value_or(-1) << '\n';
    }
}
