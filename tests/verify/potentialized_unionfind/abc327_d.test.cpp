// verification-helper: PROBLEM https://atcoder.jp/contests/abc327/tasks/abc327_d
#include "../../../DataStructure/BipartiteUnionFind.hpp"
#include <iostream>
#include <vector>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n, m;
    std::cin >> n >> m;
    BipartiteUnionFind uf(n);
    std::vector<int> a(m);
    for (int& x : a) std::cin >> x;
    for (int x : a) {
        int y;
        std::cin >> y;
        uf.add_edge(x - 1, y - 1);
    }
    std::cout << (uf.is_bipartite() ? "Yes" : "No") << '\n';
}
