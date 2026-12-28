// verification-helper: PROBLEM https://atcoder.jp/contests/practice2/tasks/practice2_h
#include "../../../Graph/TwoSAT.hpp"

#include <array>
#include <cstdlib>
#include <iostream>
#include <vector>

int main() {
    int n, d;
    std::cin >> n >> d;
    std::vector<std::array<int, 2>> x(n);
    for (auto& p : x) std::cin >> p[0] >> p[1];
    TwoSAT ts(n);
    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < i; ++j) {
            for (int f = 0; f < 2; ++f) {
                for (int g = 0; g < 2; ++g) {
                    if (std::abs(x[i][f] - x[j][g]) < d) ts.forbid(i, f, j, g);
                }
            }
        }
    }
    if (!ts.satisfiable()) {
        std::cout << "No\n";
        return 0;
    }
    std::cout << "Yes\n";
    auto ans = ts.answer();
    for (int i = 0; i < n; ++i) std::cout << x[i][ans[i]] << '\n';
}
