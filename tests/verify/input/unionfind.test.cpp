// verification-helper: PROBLEM https://judge.yosupo.jp/problem/unionfind
#include "../../../Others/FastIO.hpp"
#define INPUT_FASTIO
#include "../../../Others/Input.hpp"
#include "../../../DataStructure/UnionFind.hpp"

int main() {
    INT(n, q);
    VI3_(t, u, v, q);
    UnionFind uf(n);
    for (int i = 0; i < q; ++i) {
        if (t[i] == 0) uf.unite(u[i], v[i]);
        else input::io.write(int(uf.same(u[i], v[i])));
    }
}
