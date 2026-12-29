// verification-helper: PROBLEM https://judge.yosupo.jp/problem/polynomial_taylor_shift
#include "../../../Math/FormalPowerSeries.hpp"
#include "io.hpp"

int main() {
    SeriesIO io;
    int n;
    if (!io.stream.read(n)) return 1;
    int c;
    io.stream.read(c);
    io.write(io.read(n).taylor_shift(c));
}
