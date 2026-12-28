// verification-helper: PROBLEM https://judge.yosupo.jp/problem/unionfind_with_potential
#include "../../../DataStructure/PartiallyPersistentPotentializedUnionFind.hpp"
#include "../../../Math/ModInt.hpp"
#include <iostream>
#include <vector>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n, q;
    std::cin >> n >> q;
    using Group = PotentialAdditiveGroup<ModInt998244353>;
    PartiallyPersistentPotentializedUnionFind<Group> uf(n);
    struct Query { int index, u, v; std::size_t time; };
    std::vector<Query> queries;
    std::vector<int> answer(q);
    for (int i = 0; i < q; ++i) {
        int type, u, v;
        std::cin >> type >> u >> v;
        if (type == 0) {
            int x;
            std::cin >> x;
            answer[i] = uf.add_constraint(u, v, x);
        } else {
            queries.push_back({i, u, v, uf.time()});
        }
    }
    // 全ての更新が終了してから、照会時点の差を復元する。
    for (auto [i, u, v, t] : queries) {
        auto d = uf.try_diff(u, v, t);
        answer[i] = d ? int(d->val()) : -1;
    }
    for (int a : answer) std::cout << a << '\n';
}
