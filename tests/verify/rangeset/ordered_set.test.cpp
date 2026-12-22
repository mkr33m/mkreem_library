// verification-helper: PROBLEM https://judge.yosupo.jp/problem/ordered_set
#include <iostream>
#include "../../../DataStructure/RangeSet.hpp"

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n, q;
    std::cin >> n >> q;
    RangeSetOrderStatistic<int> values;
    while (n--) {
        int x;
        std::cin >> x;
        values.insert(x);
    }
    while (q--) {
        int type, x;
        std::cin >> type >> x;
        if (type == 0) values.insert(x);
        else if (type == 1) values.erase(x);
        else if (type == 2) std::cout << values.kth(x - 1).value_or(-1) << '\n';
        else if (type == 3) std::cout << static_cast<long long>(values.rank(x + 1)) << '\n';
        else if (type == 4) std::cout << values.prev_le(x).value_or(-1) << '\n';
        else std::cout << values.next_ge(x).value_or(-1) << '\n';
    }
}
