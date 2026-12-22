// verification-helper: PROBLEM https://atcoder.jp/contests/abc222/tasks/abc222_f
#include "../../../DataStructure/RerootingDP.hpp"
#include "../../../Graph/Graph.hpp"

#include <algorithm>
#include <iostream>
#include <vector>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    int n;
    std::cin >> n;
    Graph<long long> tree(n);
    tree.read(n - 1, true);
    std::vector<long long> d(n);
    for (auto& x : d) {
        std::cin >> x;
    }

    // 送り手を候補に加えるのは辺を渡るときだけ。根自身は候補に含まれない。
    const RerootingDP dp(tree, rerooting_max<long long>(),
        [&](long long best, int from, int, const auto& edge) {
            return std::max(best, d[from]) + edge.cost;
        },
        [](long long best, int) { return best; },
        0LL);
    for (long long answer : dp) {
        std::cout << answer << '\n';
    }
}
