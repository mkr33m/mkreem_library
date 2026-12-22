// verification-helper: PROBLEM https://atcoder.jp/contests/abc331/tasks/abc331_d
#include <iostream>
#include <string>
#include <vector>

#include "../../../DataStructure/PrefixSum2D.hpp"

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n, q;
    std::cin >> n >> q;
    std::vector<std::string> tile(n);
    for (auto& row : tile) std::cin >> row;
    const auto black = PrefixSum2D<long long>::count(tile, 'B');
    while (q--) {
        long long a, b, c, d;
        std::cin >> a >> b >> c >> d;
        std::cout << black.sum_periodic(a, c + 1, b, d + 1) << '\n';
    }
}
