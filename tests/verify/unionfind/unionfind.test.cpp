// verification-helper: PROBLEM https://judge.yosupo.jp/problem/unionfind
#include "../../../Others/FastIO.hpp"
#include "../../../DataStructure/UnionFind.hpp"

int main() {
    FastIO io;
    int n, q;
    if (!io.read(n, q)) return 0;
    UnionFind uf(n);
    while (q--) {
        int t, u, v;
        if (!io.read(t, u, v)) return 1;
        if (t == 0) uf.merge(u, v);
        else io.write(int(uf.same(u, v)));
    }
}
