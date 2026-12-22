// verification-helper: PROBLEM https://atcoder.jp/contests/abc120/tasks/abc120_d
#include "../../../DataStructure/PotentializedUnionFindWithData.hpp"
#include <iostream>
#include <utility>
#include <vector>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n, m;
    std::cin >> n >> m;
    std::vector<std::pair<int, int>> bridges(m);
    for (auto& [a, b] : bridges) {
        std::cin >> a >> b;
        --a;
        --b;
    }
    // 島に 1 を持たせ、成分ごとに和を取る。橋を逆順に戻すときの新しい組数を引く。
    using Sum = PotentialAdditiveGroup<long long>;
    PotentializedUnionFindWithData<PotentialAdditiveGroup<int>, Sum> uf(std::vector<long long>(n, 1));
    long long disconnected = 1LL * n * (n - 1) / 2;
    std::vector<long long> ans(m);
    for (int i = m - 1; i >= 0; --i) {
        ans[i] = disconnected;
        auto [a, b] = bridges[i];
        long long pairs = uf.component_data(a) * uf.component_data(b);
        if (uf.merge(a, b, 0)) disconnected -= pairs;
    }
    for (long long x : ans) std::cout << x << '\n';
}
