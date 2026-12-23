// verification-helper: PROBLEM https://judge.yosupo.jp/problem/vertex_add_range_contour_sum_on_tree
#include "../../../Graph/CentroidDecomposition.hpp"
#include "../../../DataStructure/FenwickTree.hpp"
#include <algorithm>
#include <iostream>
#include <vector>

using Fenwick = FenwickTree<long long>;
long long range_sum(const Fenwick& f, int l, int r) {
    if (r <= 0 || l >= f.size()) return 0;
    return f.sum(std::max(0, l), std::min(r, f.size()));
}

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n, q;
    std::cin >> n >> q;
    std::vector<long long> values(n);
    for (auto& x : values) std::cin >> x;
    Tree<> t(n);
    for (int i = 1, u, v; i < n; ++i) {
        std::cin >> u >> v;
        t.add_edge(u, v);
    }
    CentroidDecomposition cd(t);
    // total[c] は c の成分全体、part[child] は親重心 c から測った枝別の距離表。
    std::vector<Fenwick> total(n), part(n);
    std::vector<long long> sums, branch;
    for (int c : cd.order()) {
        sums.assign(1, values[c]);
        cd.for_each_branch(c, [&](int child, int l, int r) {
            branch.clear();
            for (int i = l; i < r; ++i) {
                int v = cd.vertex_at(i), d = cd.distance_to_ancestor(v, c);
                if (int(branch.size()) <= d) branch.resize(d + 1);
                branch[d] += values[v];
            }
            if (sums.size() < branch.size()) sums.resize(branch.size());
            for (int j = 1; j < int(branch.size()); ++j) sums[j] += branch[j];
            part[child] = Fenwick(branch);
        });
        total[c] = Fenwick(sums);
    }
    while (q--) {
        int type, u;
        std::cin >> type >> u;
        if (type == 0) {
            long long x;
            std::cin >> x;
            cd.for_each_ancestor(u, [&](int c, int d, int child) {
                total[c].add(d, x);
                if (child != -1) part[child].add(d, x);
            });
        } else {
            int l, r;
            std::cin >> l >> r;
            long long ans = 0;
            cd.for_each_ancestor(u, [&](int c, int d, int child) {
                ans += range_sum(total[c], l - d, r - d);
                if (child != -1) ans -= range_sum(part[child], l - d, r - d);
            });
            std::cout << ans << '\n';
        }
    }
}
