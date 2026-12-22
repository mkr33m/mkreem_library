// verification-helper: PROBLEM https://judge.yosupo.jp/problem/unionfind
#include "../../../DataStructure/PartiallyPersistentUnionFind.hpp"
#include <cstddef>
#include <iostream>
#include <vector>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n, q;
    std::cin >> n >> q;
    PartiallyPersistentUnionFind uf(n);
    struct Query { int u, v; std::size_t time; };
    std::vector<Query> queries;
    while (q--) {
        int t, u, v;
        std::cin >> t >> u >> v;
        if (t == 0) uf.merge(u, v);
        else queries.push_back({u, v, uf.time()});
    }
    // 全更新の後で過去の連結性を求め、初めてつながった時刻とも照合する。
    for (auto [u, v, t] : queries) {
        bool connected = uf.same(u, v, t);
        auto first = uf.first_connected(u, v);
        if (connected != (first && *first <= t)) return 1;
        std::cout << connected << '\n';
    }
}
