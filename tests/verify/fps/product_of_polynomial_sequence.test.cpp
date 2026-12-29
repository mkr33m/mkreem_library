// verification-helper: PROBLEM https://judge.yosupo.jp/problem/product_of_polynomial_sequence
#include "../../../Math/FormalPowerSeries.hpp"
#include "io.hpp"

int main() {
    SeriesIO io;
    int n;
    if (!io.stream.read(n)) return 1;
    std::vector<Poly> polys;
    polys.reserve(n);
    for (int i = 0; i < n; ++i) {
        int d;
        io.stream.read(d);
        polys.push_back(io.read(d + 1));
    }
    io.write(Poly::product(std::move(polys)));
}
