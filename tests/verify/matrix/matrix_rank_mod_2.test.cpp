// verification-helper: PROBLEM https://judge.yosupo.jp/problem/matrix_rank_mod_2
#include "../../../Math/BinaryMatrix.hpp"
#include <iostream>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    using M = BinaryMatrix;
    int n, m;
    std::cin >> n >> m;
    if (!n || !m) {
        std::cout << 0 << '\n';
        return 0;
    }
    if (n <= m || m >= 64) {
        M a(n, m);
        std::cin >> a;
        std::cout << (n <= m ? a.rank() : a.transpose().rank()) << '\n';
        return 0;
    }
    // 縦長の単一ケースでは、一部の行だけで列フルランクになれば答えが確定する。
    const int prefix = n >= 1024 ? 2*m : 0;
    M first(prefix, m);
    if (prefix) {
        std::cin >> first;
        if (first.rank() == m) {
            std::cout << m << '\n';
            return 0;
        }
    }
    // 短い行が大量にあるときは入力をまとめ、転置先に直接格納する。
    M a(m, n);
    for (int i = 0; i < prefix; ++i)
        for (int j = 0; j < m; ++j) a.set(j, i, first.get(i, j));
    char buf[1 << 16];
    int i = prefix, j = 0;
    while (i < n) {
        std::cin.read(buf, sizeof(buf));
        const int size = int(std::cin.gcount());
        if (!size) return 1;
        for (int t = 0; t < size && i < n; ++t) {
            if (buf[t] <= ' ') continue;
            if (buf[t] == '1') a.set(j, i, true);
            if (++j == m) {
                j = 0;
                ++i;
            }
        }
    }
    std::cout << a.rank() << '\n';
}
