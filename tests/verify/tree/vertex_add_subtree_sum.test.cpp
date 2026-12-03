// verification-helper: PROBLEM https://judge.yosupo.jp/problem/vertex_add_subtree_sum
#include "../../../Graph/Tree.hpp"

#include <atcoder/fenwicktree>
#include <iostream>
#include <vector>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    int n, q;
    std::cin >> n >> q;
    std::vector<long long> values(n);
    for (auto& value : values) {
        std::cin >> value;
    }
    Tree<> tree(n);
    for (int v = 1; v < n; ++v) {
        int parent;
        std::cin >> parent;
        tree.add_directed_edge(parent, v);
    }
    tree.build();
    atcoder::fenwick_tree<long long> sums(n);
    const auto& order = tree.get_order();
    for (int i = 0; i < n; ++i) {
        sums.add(i, values[order[i]]);
    }
    while (q--) {
        int type, v;
        std::cin >> type >> v;
        auto [l, r] = tree.get_subtree_range(v);
        if (type == 0) {
            long long value;
            std::cin >> value;
            sums.add(l, value);
        } else {
            std::cout << sums.sum(l, r) << '\n';
        }
    }
}
