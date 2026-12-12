// verification-helper: PROBLEM https://atcoder.jp/contests/abc167/tasks/abc167_d
#include <cassert>
#include <iostream>
#include "../../../Algorithm/Doubling.hpp"
#include "../../../Algorithm/LazyDoubling.hpp"
#include "../../../Algorithm/SparseDoubling.hpp"
#include "../../../Graph/FunctionalGraph.hpp"

int main() {
    int n;
    std::uint64_t k;
    std::cin >> n >> k;
    std::vector<int> p(n);
    for (int& v : p) { std::cin >> v; --v; }
    FunctionalGraph fg(p);
    int ans = fg.jump(0, k);
    std::uint64_t d = fg.dist_to_cycle(0), c = fg.cycle_size(0);
    // Reduce the huge K before asking the ordinary and memoized tables.
    std::uint64_t r = k < d ? k : d + (k - d) % c;
    Doubling<> db(p, r);
    assert(db.to(0, r) == ans);
    LazyDoubling<> lazy(p);
    assert(lazy.to(0, r) == ans);
    SparseDoubling<int> sparse([&](int v){ return p[v]; });
    assert(sparse.to(0, r) == ans);
    std::cout << ans + 1 << '\n';
}
