// verification-helper: PROBLEM https://judge.yosupo.jp/problem/matrix_product
#include "yosupo_io.hpp"
#include "../../../Math/SparseMatrix.hpp"

int main() {
    using namespace matrix_io;
    using S = SparseMatrix<AddMulOps<Mint>>;
    int n = in.read(), m = in.read(), k = in.read();
    std::vector<S::Entry> entries;
    entries.reserve(std::size_t(n) * m);
    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < m; ++j) {
            int x = in.read();
            if (x) entries.push_back({i, j, Mint::raw(x)});
        }
    }
    Mat<Mint> b(m,k);
    in.matrix(b);
    out.matrix(S(n,m,entries) * b);
}
