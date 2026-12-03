// verification-helper: PROBLEM https://judge.u-aizu.ac.jp/onlinejudge/description.jsp?id=GRL_5_B
#include "../../../Graph/Tree.hpp"

#include <iostream>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    int n;
    std::cin >> n;
    Tree<long long> tree(n);
    tree.read(true, false, 0);
    for (long long distance : tree.get_eccentricities()) {
        std::cout << distance << '\n';
    }
}
