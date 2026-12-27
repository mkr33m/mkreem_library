// verification-helper: PROBLEM https://atcoder.jp/contests/abc368/tasks/abc368_d
#include "../../../Graph/TreeImos.hpp"
#include <iostream>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n, k;
    std::cin >> n >> k;
    Tree<> tree(n);
    tree.read_undirected();
    TreeImos<int> imos(tree);
    // 指定頂点を順に結んだ経路の和集合が、求める最小の部分木。
    int prev;
    std::cin >> prev;
    imos.add_path(prev - 1, prev - 1);
    for (int i = 1; i < k; ++i) {
        int v;
        std::cin >> v;
        imos.add_path(prev - 1, v - 1);
        prev = v;
    }
    int answer = 0;
    for (int count : imos.vertex_values()) answer += count > 0;
    std::cout << answer << '\n';
}
