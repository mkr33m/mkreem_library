// verification-helper: PROBLEM https://judge.yosupo.jp/problem/predecessor_problem
#include <iostream>
#include <string>
#include <vector>
#include "../../../DataStructure/RangeSet.hpp"

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n, q;
    std::cin >> n >> q;
    RangeSet<int> values;
    {
        std::string t;
        std::cin >> t;
        std::vector<int> initial;
        initial.reserve(n);
        for (int i = 0; i < n; ++i) {
            if (t[i] == '1') initial.push_back(i);
        }
        values.build_sorted(initial);
    }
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
