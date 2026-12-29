// verification-helper: PROBLEM https://judge.yosupo.jp/problem/dynamic_tree_vertex_add_subtree_sum
#include "../../../DataStructure/OfflineDynamicForestSum.hpp"
#include "../../../Others/FastIO.hpp"
#include <vector>

int main() {
    FastIO io;
    io.try_map_input();
    int n, q;
    io.read(n, q);
    std::vector<long long> a(n);
    io.read_n(a.data(), a.size());
    OfflineDynamicForestSum<long long> tree(std::move(a));
    tree.reserve(q);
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
    for (int i = 1; i < n; ++i) {
        int u = next(), v = next();
        tree.link(u, v);
    }
    while (q--) {
        int t = next(), u = next(), v = next();
        if (t == 0) {
            remaining += 2;
            int w = next(), x = next();
            tree.cut(u, v);
            tree.link(w, x);
        } else if (t == 1) {
            tree.add(u, v);
        } else {
            tree.query_subtree_sum(v, u);
        }
    }
    for (auto x : tree.solve()) io.write(x);
}
