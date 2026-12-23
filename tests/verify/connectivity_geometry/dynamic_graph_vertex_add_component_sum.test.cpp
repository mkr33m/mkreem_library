// verification-helper: PROBLEM https://judge.yosupo.jp/problem/dynamic_graph_vertex_add_component_sum
#include "../../../Graph/OfflineDynamicConnectivity.hpp"
#include <iostream>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n, q;
    std::cin >> n >> q;
    std::vector<long long> a(n);
    for (auto& x : a) std::cin >> x;
    OfflineDynamicConnectivity dc(std::move(a));
    while (q--) {
        int t, u;
        std::cin >> t >> u;
        if (t < 2) {
            int v;
            std::cin >> v;
            if (t == 0) dc.add_edge(u, v);
            else dc.remove_edge(u, v);
        } else if (t == 2) {
            long long x;
            std::cin >> x;
            dc.add_value(u, x);
        } else {
            dc.query_sum(u);
        }
    }
    for (long long sum : dc.solve()) std::cout << sum << '\n';
}
