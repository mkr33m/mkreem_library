// verification-helper: PROBLEM https://atcoder.jp/contests/abc127/tasks/abc127_f
#include "../../../DataStructure/SlopeTrick.hpp"
#include <iostream>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int q;
    std::cin >> q;
    SlopeTrick<> f;
    f.reserve(q);
    while (q--) {
        int type;
        std::cin >> type;
        if (type == 1) {
            long long a, b;
            std::cin >> a >> b;
            f.add_abs(a);
            f.add_all(b);
        } else {
            std::cout << *f.argmin().first << ' ' << f.min_value() << '\n';
        }
    }
}
