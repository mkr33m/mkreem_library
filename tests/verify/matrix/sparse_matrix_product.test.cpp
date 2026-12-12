// verification-helper: PROBLEM https://judge.yosupo.jp/problem/matrix_product
#include <atcoder/modint>
#include <iostream>
#include "../../../Math/SparseMatrix.hpp"

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    using mint = atcoder::modint998244353;
    using S = SparseMatrix<AddMulOps<mint>>;
    int n, m, k;
    std::cin >> n >> m >> k;
    std::vector<S::Entry> entries;
    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < m; ++j) {
            int x;
            std::cin >> x;
            if (x) entries.push_back({i,j,x});
        }
    }
    Mat<mint> b(m,k);
    std::cin >> b;
    std::cout << S(n,m,entries) * b << '\n';
}
