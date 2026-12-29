// verification-helper: PROBLEM https://judge.yosupo.jp/problem/sqrt_of_formal_power_series
#include "../../../Math/FormalPowerSeries.hpp"
#include "io.hpp"

int main() {
    SeriesIO io;
    int n;
    if (!io.stream.read(n)) return 1;
    if (auto g = io.read(n).sqrt()) io.write(*g);
    else io.stream.write(-1);
}
