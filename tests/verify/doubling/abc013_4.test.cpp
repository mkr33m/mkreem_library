// verification-helper: PROBLEM https://atcoder.jp/contests/abc013/tasks/abc013_4
#include <cassert>
#include <iostream>
#include <numeric>
#include "../../../Algorithm/BidirectionalDoubling.hpp"

int main() {
    int n, m;
    std::uint64_t d;
    std::cin >> n >> m >> d;
    std::vector<int> order(n), p(n);
    std::iota(order.begin(), order.end(), 0);
    for (int i = 0; i < m; ++i) {
        int a; std::cin >> a;
        std::swap(order[a - 1], order[a]);
    }
    for (int i = 0; i < n; ++i) p[order[i]] = i;
    BidirectionalDoubling<> db(p, d);
    for (int v = 0; v < n; ++v) {
        int u = db.to_forward(v, d);
        assert(db.to_backward(u, d) == v);
        std::cout << u + 1 << '\n';
    }
}
