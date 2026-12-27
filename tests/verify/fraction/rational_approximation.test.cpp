// verification-helper: PROBLEM https://judge.yosupo.jp/problem/rational_approximation
#include "../../../Math/SternBrocot.hpp"
#include "../../../Others/FastIO.hpp"

int main() {
    FastIO io;
    int t;
    if (!io.read(t)) return 0;
    while (t--) {
        int n, x, y;
        io.read(n, x, y);
        auto [l, r] = SternBrocot<int>::approximate(x, y, n);
        io.writeln(l.num(), l.den(), r.num(), r.den());
    }
}
