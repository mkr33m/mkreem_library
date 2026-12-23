// verification-helper: PROBLEM https://judge.yosupo.jp/problem/range_chmin_chmax_add_range_sum
#include "../../../DataStructure/SegmentTreeBeats.hpp"
#include <iostream>
#include <vector>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n, q;
    std::cin >> n >> q;
    std::vector<long long> a(n);
    for (auto& x : a) std::cin >> x;
    SegmentTreeBeats<long long> seg(a);
    while (q--) {
        int type, l, r;
        std::cin >> type >> l >> r;
        if (type == 3) std::cout << seg.sum(l, r) << '\n';
        else {
            long long x;
            std::cin >> x;
            if (type == 0) seg.chmin(l, r, x);
            if (type == 1) seg.chmax(l, r, x);
            if (type == 2) seg.add(l, r, x);
        }
    }
}
