// verification-helper: PROBLEM https://judge.yosupo.jp/problem/min_cost_b_flow
#include "../../../Graph/MinCostBFlow.hpp"
#include "../../../Others/FastIO.hpp"

int main() {
    FastIO io;
    int n, m;
    if (!io.read(n, m)) return 1;
    MinCostBFlow<> g(n);
    g.reserve(m);
    for (int v = 0; v < n; ++v) {
        long long b;
        if (!io.read(b)) return 1;
        g.add_supply(v, b);
    }
    for (int i = 0; i < m; ++i) {
        int s, t;
        long long l, u, c;
        if (!io.read(s, t, l, u, c)) return 1;
        g.add_edge(s, t, l, u, c);
    }
    if (!g.solve()) {
        io.write("infeasible");
        return 0;
    }
    auto cost = g.cost();
    unsigned __int128 z = cost;
    if (cost < 0) {
        io.put('-');
        z = -z;
    }
    char digits[40];
    int len = 0;
    do {
        digits[len++] = char('0' + z % 10);
        z /= 10;
    } while (z);
    while (len) io.put(digits[--len]);
    io.put('\n');
    for (int v = 0; v < n; ++v) io.write(g.potential(v));
    for (int i = 0; i < m; ++i) io.write(g.get_edge(i).flow);
}
