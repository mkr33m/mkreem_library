// verification-helper: PROBLEM https://judge.yosupo.jp/problem/assignment
#include "../../../Graph/MinCostFlow.hpp"
#include "../../../Others/FastIO.hpp"

int main() {
    FastIO io;
    int n;
    if (!io.read(n)) return 1;
    const int s = 2 * n, t = s + 1;
    MinCostFlow<int, long long> g(t + 1);
    g.reserve(n * n + 2 * n);
    std::vector<int> row(n);
    for (int i = 0; i < n; ++i) {
        if (!io.read(row)) return 1;
        for (int j = 0; j < n; ++j) g.add_edge(i, n + j, 1, row[j]);
    }
    for (int i = 0; i < n; ++i) {
        g.add_edge(s, i, 1, 0);
        g.add_edge(n + i, t, 1, 0);
    }
    io.write(g.flow(s, t, n).second);
    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < n; ++j) {
            if (g.get_edge(i * n + j).flow) {
                io.write(j, i + 1 == n ? '\n' : ' ');
                break;
            }
        }
    }
}
