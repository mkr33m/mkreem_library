// verification-helper: PROBLEM https://atcoder.jp/contests/agc002/tasks/agc002_d
#include "../../../Algorithm/parallel_binary_search.hpp"
#include "../../../DataStructure/RollbackUnionFind.hpp"
#include "../../../Others/FastIO.hpp"
#include <cstddef>
#include <utility>
#include <vector>

int main() {
    FastIO io;
    int n, m;
    if (!io.read(n, m)) return 0;
    std::vector<std::pair<int, int>> edges(m);
    for (auto& [u, v] : edges) {
        io.read(u, v);
        --u;
        --v;
    }
    int q;
    if (!io.read(q)) return 0;
    struct Query { int x, y, z; };
    std::vector<Query> queries(q);
    for (auto& [x, y, z] : queries) {
        io.read(x, y, z);
        --x;
        --y;
    }

    // 辺を先頭から t 本使うとき、2 人の連結成分の和集合が z 頂点以上になるか。
    RollbackUnionFind uf(n);
    auto ans = parallel_binary_search_rollback(m, q,
        [&](int i) { uf.merge(edges[i].first, edges[i].second); },
        [&](int id) {
            const auto [x, y, z] = queries[id];
            int a = uf.root(x), b = uf.root(y);
            return uf.size(a) + (a == b ? 0 : uf.size(b)) >= z;
        },
        [&] { return uf.snapshot(); },
        [&](std::size_t t) { uf.rollback(t); });
    for (int t : ans) io.write(t);
}
