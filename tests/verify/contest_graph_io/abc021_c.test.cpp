// verification-helper: PROBLEM https://atcoder.jp/contests/abc021/tasks/abc021_c
#include "../../../Graph/Graph.hpp"
#include "../../../Others/FastIO.hpp"
#include "../../../Math/ModInt.hpp"

int main() {
    FastIO io;
    int n, a, b, m;
    if (!io.read(n, a, b, m)) return 1;
    Graph<> g(n);
    if (!g.read_undirected(io, m)) return 1;
    auto result = g.count_weighted_shortest_paths<ModInt1000000007>(a - 1);
    io.write(result.second[b - 1].val());
}
