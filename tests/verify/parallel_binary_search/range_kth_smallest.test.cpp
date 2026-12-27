// verification-helper: PROBLEM https://judge.yosupo.jp/problem/range_kth_smallest
#include "../../../Algorithm/parallel_binary_search.hpp"
#include "../../../DataStructure/FenwickTree.hpp"
#include "../../../Others/FastIO.hpp"
#include <algorithm>
#include <utility>
#include <vector>

int main() {
    FastIO io;
    int n, q;
    if (!io.read(n, q)) return 0;
    std::vector<std::pair<int, int>> a(n);
    for (int i = 0; i < n; ++i) {
        io.read(a[i].first);
        a[i].second = i;
    }
    struct Query { int l, r, k; };
    std::vector<Query> queries(q);
    for (auto& [l, r, k] : queries) io.read(l, r, k);

    // 値の小さい順に同値の位置をまとめて追加し、区間内の個数が初めて k を超える値を探す。
    std::sort(a.begin(), a.end());
    std::vector<int> first;
    for (int i = 0; i < n; ++i) {
        if (i == 0 || a[i - 1].first != a[i].first) first.push_back(i);
    }
    int m = int(first.size());
    first.push_back(n);
    FenwickTree<int> bit;
    auto ans = parallel_binary_search(m, q,
        [&] { bit = FenwickTree<int>(n); },
        [&](int l, int r) {
            for (int j = first[l]; j < first[r]; ++j) bit.add(a[j].second, 1);
        },
        [&](int id) {
            const auto [l, r, k] = queries[id];
            return bit.sum(l, r) > k;
        });
    for (int t : ans) io.write(a[first[t - 1]].first);
}
