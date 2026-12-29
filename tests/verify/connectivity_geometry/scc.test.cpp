// verification-helper: PROBLEM https://judge.yosupo.jp/problem/scc
#include "../../../Graph/Graph.hpp"
#include "../../../Others/FastIO.hpp"
#define INPUT_FASTIO
#include "../../../Others/Input.hpp"

int main() {
    INT(n, m);
    Graph<> g(n);
    g.read(m, false, true, 0);
    auto s = g.scc();
    out(s.size());
    for (const auto& group : s.groups) out(group.size(), group);
}
