// verification-helper: PROBLEM https://judge.yosupo.jp/problem/system_of_linear_equations
#include "../../../Math/Matrix.hpp"
#include "yosupo_io.hpp"

int main() {
    using namespace matrix_io;
    using M = Mat<Mint>;
    int n = in.read(), m = in.read();
    M a(n, m);
    in.matrix(a);
    M::Vector b(n);
    for (auto& x : b) x = Mint::raw(in.read());
    auto solution = a.solve(b);
    if (!solution) {
        out.write(-1);
        return 0;
    }
    auto print = [](const M::Vector& v) {
        for (int j = 0; j < int(v.size()); ++j)
            out.write(v[j].val(), j + 1 == int(v.size()) ? '\n' : ' ');
    };
    out.write(solution->basis.size());
    print(solution->particular);
    for (const auto& v : solution->basis) print(v);
}
