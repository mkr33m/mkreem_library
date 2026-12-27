// verification-helper: PROBLEM https://judge.yosupo.jp/problem/segment_add_get_min
#include "../../../DataStructure/LiChaoTree.hpp"
#include <iostream>
#include <vector>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n, q;
    std::cin >> n >> q;
    struct Query {
        int type;
        long long l, r, a, b;
    };
    std::vector<Query> qs(n + q);
    std::vector<long long> xs;
    for (int i = 0; i < n + q; ++i) {
        auto& t = qs[i];
        if (i >= n) std::cin >> t.type;
        if (t.type == 0) std::cin >> t.l >> t.r >> t.a >> t.b;
        else {
            std::cin >> t.l;
            xs.push_back(t.l);
        }
    }
    LiChaoTree<long long> tree(std::move(xs));
    tree.reserve(2 * q);
    for (const auto& t : qs) {
        if (t.type == 0) tree.add_segment(t.l, t.r, t.a, t.b);
        else if (auto ans = tree.query(t.l)) std::cout << static_cast<long long>(ans->first) << '\n';
        else std::cout << "INFINITY\n";
    }
}
