// verification-helper: PROBLEM https://judge.yosupo.jp/problem/system_of_linear_equations_mod_2
#include "../../../Math/BinaryMatrix.hpp"
#include <iostream>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    using M = BinaryMatrix;
    int n, m;
    std::cin >> n >> m;
    M a(n, m);
    std::cin >> a;
    M::Vector b(n);
    std::string s;
    std::cin >> s;
    for (int i = 0; i < n; ++i) b[i] = s[i] - '0';
    auto solution = a.solve(b);
    if (!solution) {
        std::cout << -1 << '\n';
        return 0;
    }
    std::string row(m, '0');
    auto print = [&](const M::Vector& v) {
        for (int j = 0; j < m; ++j) row[j] = char('0' + v[j]);
        std::cout << row << '\n';
    };
    std::cout << solution->basis.size() << '\n';
    print(solution->particular);
    for (const auto& v : solution->basis) print(v);
}
