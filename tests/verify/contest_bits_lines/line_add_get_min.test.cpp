// verification-helper: PROBLEM https://judge.yosupo.jp/problem/line_add_get_min
#include "../../../DataStructure/LiChaoTree.hpp"
#include <iostream>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n, q;
    std::cin >> n >> q;
    LiChaoTree<long long> tree(-1000000000LL, 1000000001LL);
    auto add = [&] {
        long long a, b;
        std::cin >> a >> b;
        tree.add_line(a, b);
    };
    for (int i = 0; i < n; ++i) add();
    while (q--) {
        int type;
        std::cin >> type;
        if (type == 0) add();
        else {
            long long x;
            std::cin >> x;
            std::cout << static_cast<long long>(tree.query(x)->first) << '\n';
        }
    }
}
