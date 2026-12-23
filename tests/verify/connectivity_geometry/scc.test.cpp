// verification-helper: PROBLEM https://judge.yosupo.jp/problem/scc
#include "../../../Graph/Graph.hpp"
#include "../../../Others/Input.hpp"

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    INT(n, m);
    Graph<> g(n);
    g.read(m, false, true, 0);
    auto s = g.scc();
    std::cout << s.size() << '\n';
    for (const auto& group : s.groups) {
        std::cout << group.size();
        for (int v : group) std::cout << ' ' << v;
        std::cout << '\n';
    }
}
