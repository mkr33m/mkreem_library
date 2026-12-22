// verification-helper: PROBLEM https://judge.yosupo.jp/problem/persistent_unionfind
#include "../../../DataStructure/RollbackPotentializedUnionFind.hpp"
#include <iostream>
#include <vector>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n, q;
    std::cin >> n >> q;
    struct Query { int type, u, v; };
    std::vector<Query> queries(q + 1);
    std::vector<std::vector<int>> children(q + 1);
    std::vector<int> answer(q + 1, -1);
    for (int i = 1; i <= q; ++i) {
        auto& [type, u, v] = queries[i];
        int k;
        std::cin >> type >> k >> u >> v;
        children[k + 1].push_back(i); // 初期状態 -1 を 0 に対応させる
    }

    RollbackPotentializedUnionFind<PotentialAdditiveGroup<int>> uf(n);
    std::vector<int> stack{0};
    while (!stack.empty()) {
        int i = stack.back();
        stack.pop_back();
        if (i < 0) {
            uf.undo();
            continue;
        }
        if (i > 0) {
            auto [type, u, v] = queries[i];
            // p(v) = v とし、連結性とともに復元したポテンシャル差も確認する。
            if (type == 1) {
                answer[i] = uf.try_diff(u, v) == u - v;
                continue;
            }
            uf.merge(u, v, u - v);
            stack.push_back(-i); // 子孫の処理後、重複辺を含めて 1 手戻す
        }
        for (int child : children[i]) stack.push_back(child);
    }
    for (int a : answer) {
        if (a != -1) std::cout << a << '\n';
    }
}
