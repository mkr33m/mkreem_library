// verification-helper: PROBLEM https://atcoder.jp/contests/agc002/tasks/agc002_d
#include "../../../DataStructure/PartiallyPersistentUnionFind.hpp"
#include <iostream>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n, m;
    std::cin >> n >> m;
    PartiallyPersistentUnionFind uf(n);
    for (int i = 0; i < m; ++i) {
        int a, b;
        std::cin >> a >> b;
        uf.merge(a - 1, b - 1);
    }
    int q;
    std::cin >> q;
    while (q--) {
        int x, y, z;
        std::cin >> x >> y >> z;
        // 辺 1..t で 2 人が訪問できる頂点数が z 以上になる最初の時刻。
        int lo = 0, hi = m;
        while (hi - lo > 1) {
            int t = (lo + hi) / 2;
            int a = uf.root(x - 1, t), b = uf.root(y - 1, t);
            int count = uf.size(a, t) + (a == b ? 0 : uf.size(b, t));
            if (count >= z) hi = t;
            else lo = t;
        }
        std::cout << hi << '\n';
    }
}
