// verification-helper: PROBLEM https://atcoder.jp/contests/abc014/tasks/abc014_4
#include <iostream>
#include <vector>
#include "../../../Algorithm/TreeMo.hpp"

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n, q;
    std::cin >> n;
    Tree<int> tree(n);
    tree.read();
    int length = 0;
    TreeMo mo(tree, [&](int) { ++length; }, [&](int) { --length; }, TreeMoMode::Edge);
    std::cin >> q;
    mo.reserve(q);
    while (q--) {
        int u, v;
        std::cin >> u >> v;
        mo.add_query(u - 1, v - 1);
    }
    for (int x : mo.solve_all([&] { return length + 1; })) std::cout << x << '\n';
}
