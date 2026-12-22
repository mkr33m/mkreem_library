// verification-helper: PROBLEM https://judge.yosupo.jp/problem/persistent_unionfind
#include "../../../DataStructure/RollbackUnionFind.hpp"
#include <iostream>
#include <vector>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n, q;
    std::cin >> n >> q;
    struct Query { int type, u, v, next; };
    std::vector<Query> queries(q + 1);
    std::vector<int> first(q + 1), answer(q + 1, -1);
    for (int i = 1; i <= q; ++i) {
        int k;
        auto& [type, u, v, next] = queries[i];
        std::cin >> type >> k >> u >> v;
        next = first[k + 1];
        first[k + 1] = i;
    }

    // 版の木で正の番号は入るとき、負の番号は戻るとき。0 は初期版。
    RollbackUnionFind uf(n);
    std::vector<int> stack{0};
    while (!stack.empty()) {
        int i = stack.back();
        stack.pop_back();
        if (i < 0) {
            uf.undo();
            continue;
        }
        if (i > 0) {
            const auto& query = queries[i];
            if (query.type == 1) {
                answer[i] = uf.same(query.u, query.v);
                continue;
            }
            uf.merge(query.u, query.v);
            stack.push_back(-i); // 重複した辺も 1 回戻す。
        }
        for (int j = first[i]; j; j = queries[j].next) stack.push_back(j);
    }
    for (int x : answer) if (x != -1) std::cout << x << '\n';
}
