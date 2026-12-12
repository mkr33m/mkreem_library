// verification-helper: PROBLEM https://atcoder.jp/contests/abc241/tasks/abc241_e
#include <cassert>
#include <iostream>
#include "../../../Graph/FunctionalGraphMonoid.hpp"
#include "../../../Graph/FunctionalGraphGroup.hpp"

long long add(long long a, long long b) { return a + b; }
long long zero() { return 0; }
long long neg(long long a) { return -a; }

int main() {
    int n;
    std::uint64_t k;
    std::cin >> n >> k;
    std::vector<long long> a(n);
    std::vector<int> p(n);
    for (int i = 0; i < n; ++i) {
        std::cin >> a[i];
        p[i] = (i + a[i]) % n;
    }
    FunctionalGraphMonoid<long long, add, zero> mon(p, a);
    FunctionalGraphGroup<long long, add, zero, neg> group(p, a);
    auto ans = mon.prod(0, k);
    assert(ans == group.prod(0, k));
    std::cout << ans << '\n';
}
