// verification-helper: PROBLEM https://judge.yosupo.jp/problem/dynamic_tree_vertex_add_path_sum
#include "../../../DataStructure/OfflineDynamicTreePath.hpp"
#include "../../../Others/FastIO.hpp"
#include <vector>

int main() {
    FastIO io;
    io.try_map_input();
    int n, q;
    io.read(n, q);
    std::vector<long long> a(n);
    io.read_n(a.data(), a.size());
    // 各操作の最小フィールド数だけを先に数え、追加の引数は種類が判明してから数える。
    int remaining = 2 * (n - 1) + 3 * q, pos = 0, len = 0;
    unsigned buf[4096];
    auto next = [&]() {
        if (pos == len) {
            pos = 0;
            len = std::min(4096, remaining);
            io.read_n(buf, len);
        }
        --remaining;
        return int(buf[pos++]);
    };
    std::vector<std::pair<int, int>> edges(n - 1);
    for (auto& [u, v] : edges) { u = next(); v = next(); }
    OfflineDynamicTreePath<long long, monoid::Sum<long long>::op, monoid::Sum<long long>::e, true> tree(a, std::move(edges));
    tree.reserve(q);
    while (q--) {
        int t = next(), u = next(), v = next();
        if (t == 0) {
            remaining += 2;
            int w = next(), x = next();
            tree.relink(u, v, w, x);
        } else if (t == 1) {
            a[u] += v;
            tree.set(u, a[u]);
        } else {
            tree.query_prod(u, v);
        }
    }
    for (auto x : tree.solve()) io.write(x);
}
