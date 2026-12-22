// verification-helper: PROBLEM https://judge.yosupo.jp/problem/persistent_unionfind
#include "../../../DataStructure/PersistentUnionFind.hpp"
#include <iostream>
#include <vector>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n, q;
    std::cin >> n >> q;
    PersistentUnionFind uf(n);
    // 版を作るのは辺の追加だけ。クエリ番号 -1 は初期版 0 を指す。
    std::vector<int> version(q + 1);
    for (int i = 1; i <= q; ++i) {
        int t, k, u, v;
        std::cin >> t >> k >> u >> v;
        if (t == 0) version[i] = uf.merge(u, v, version[k + 1]);
        else std::cout << uf.same(u, v, version[k + 1]) << '\n';
    }
}
