// verification-helper: PROBLEM https://judge.yosupo.jp/problem/division_of_polynomials
#include "../../../Math/FormalPowerSeries.hpp"
#include "io.hpp"

int main() {
    SeriesIO io;
    int n;
    if (!io.stream.read(n)) return 1;
    int m;
    io.stream.read(m);
    auto f = io.read(n);
    auto [q, r] = f.divmod(io.read(m));
    io.stream.writeln(q.size(), r.size());
    io.write(q);
    io.write(r);
}
