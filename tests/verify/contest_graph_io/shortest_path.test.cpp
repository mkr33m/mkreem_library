// verification-helper: PROBLEM https://judge.yosupo.jp/problem/shortest_path
#include "../../../Graph/Graph.hpp"
#include "../../../Others/FastIO.hpp"

int main() {
    FastIO io;
    int n, m, s, t;
    if (!io.read(n, m, s, t)) return 1;
    Graph<long long> g(n);
    if (!g.read_weighted_directed(io, m, 0)) return 1;
    const auto route = g.dijkstra_to(s, t);
    if (!route.reachable()) {
        io.write(-1);
        return 0;
    }
    io.writeln(route.distance, route.path.size());
    for (auto& e : route.path) io.writeln(e.from, e.to);
}
