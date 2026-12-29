// verification-helper: PROBLEM https://judge.yosupo.jp/problem/log_of_formal_power_series
#include "../../../Math/FormalPowerSeries.hpp"
#include "io.hpp"

int main() {
    SeriesIO io;
    int n;
    if (!io.stream.read(n)) return 1;
    io.write(io.read(n).log());
}
