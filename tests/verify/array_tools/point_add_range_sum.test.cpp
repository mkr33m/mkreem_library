// verification-helper: PROBLEM https://judge.yosupo.jp/problem/point_add_range_sum
#include <algorithm>
#include "../../../Others/FastIO.hpp"
#include <vector>
#include "../../../DataStructure/FenwickTree.hpp"

int main() {
    FastIO io;
    int n, q;
    if (!io.read(n, q)) return 0;
    std::vector<long long> a(n);
    for (auto& x : a) io.read(x);
    FenwickTree<long long> bit(a);
    while (q--) {
        int t, x, y;
        if (!io.read(t, x, y)) return 1;
        if (t == 0) bit.add(x, y);
        else io.write(bit.sum(x, y));
    }
}
