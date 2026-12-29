// verification-helper: PROBLEM https://judge.yosupo.jp/problem/pow_of_formal_power_series
#include "../../../Math/FormalPowerSeries.hpp"
#include "io.hpp"

int main() {
    SeriesIO io;
    int n;
    if (!io.stream.read(n)) return 1;
    long long k;
    io.stream.read(k);
    io.write(io.read(n).pow(k));
}
