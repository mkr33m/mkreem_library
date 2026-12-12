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
    // 極端に縦長のときも各行を 64 ビットに切り上げる余分な領域を抑える。
    M a(std::min(n, m), std::max(n, m));
    if (n <= m) std::cin >> a;
    else {
        std::string s;
        for (int i = 0; i < n; ++i) {
            std::cin >> s;
            for (int j = 0; j < m; ++j) a.set(j, i, s[j] == '1');
        }
    }
    std::cout << a.rank() << '\n';
}
