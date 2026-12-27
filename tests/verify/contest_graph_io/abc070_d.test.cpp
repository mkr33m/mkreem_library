// verification-helper: PROBLEM https://atcoder.jp/contests/abc070/tasks/abc070_d
#include "../../../Graph/Tree.hpp"
#include "../../../Others/FastIO.hpp"

int main() {
    FastIO io;
    int n, q, k;
    if (!io.read(n)) return 1;
    Tree<long long> tree(n);
    if (!tree.read_weighted_undirected(io) || !io.read(q, k)) return 1;
    const auto d = tree.dijkstra(k - 1, false);
    while (q--) {
        int x, y;
        if (!io.read(x, y)) return 1;
        io.write(d.dist[x - 1] + d.dist[y - 1]);
    }
}
