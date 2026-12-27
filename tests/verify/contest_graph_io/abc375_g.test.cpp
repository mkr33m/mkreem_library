// verification-helper: PROBLEM https://atcoder.jp/contests/abc375/tasks/abc375_g
#include "../../../Graph/Graph.hpp"
#include "../../../Others/FastIO.hpp"
#include <vector>

int main() {
    FastIO io;
    int n, m;
    if (!io.read(n, m)) return 1;
    Graph<long long> g(n);
    if (!g.read_weighted_undirected(io, m)) return 1;
    auto dag = g.shortest_path_dag(0, n - 1);
    // トポロジカル順の各切れ目を、どの最短路もちょうど一度またぐ。
    // またぐ辺が一本なら必須。二本以上ならそれぞれを通る最短路が別に存在する。
    std::vector<int> delta(n), ids(n), required(m);
    for (int v : dag.vertices) {
        for (auto& e : dag.out[v]) {
            ++delta[v];
            --delta[e.to];
            ids[v] ^= e.id;
            ids[e.to] ^= e.id;
        }
    }
    int count = 0, id = 0;
    for (int v : dag.vertices) {
        count += delta[v];
        id ^= ids[v];
        if (count == 1) required[id] = 1;
    }
    for (int b : required) io.write(b ? "Yes" : "No");
}
