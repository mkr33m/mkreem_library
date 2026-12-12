// verification-helper: PROBLEM https://judge.yosupo.jp/problem/system_of_linear_equations
#include "../../../Math/Matrix.hpp"
#include <atcoder/modint>
#include <iostream>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    using mint = atcoder::modint998244353;
    using M = Mat<mint>;
    int n, m;
    std::cin >> n >> m;
    M a(n, m);
    std::cin >> a;
    M::Vector b(n);
    for (auto& x : b) {
        int v;
        std::cin >> v;
        x = v;
    }
    auto solution = a.solve(b);
    if (!solution) {
        std::cout << -1 << '\n';
        return 0;
    }
    auto print = [](const M::Vector& v) {
        for (int j = 0; j < int(v.size()); ++j)
            std::cout << v[j].val() << (j + 1 == int(v.size()) ? '\n' : ' ');
    };
    std::cout << solution->basis.size() << '\n';
    print(solution->particular);
    for (const auto& v : solution->basis) print(v);
}
