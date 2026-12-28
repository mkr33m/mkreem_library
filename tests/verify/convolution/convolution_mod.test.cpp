// verification-helper: PROBLEM https://judge.yosupo.jp/problem/convolution_mod
#include "../../../Math/convolution.hpp"
#include "../../../Others/FastIO.hpp"
#include <utility>
#include <vector>

int main() {
    FastIO io;
    int n, m;
    if (!io.read(n, m)) return 1;
    int z = 1;
    while (z < n + m - 1) z *= 2;
    std::vector<unsigned> a, b;
    a.reserve(z);
    b.reserve(z);
    a.resize(n);
    b.resize(m);
    if (!io.read(a, b)) return 1;
    io.write_range(::convolution(std::move(a), std::move(b)));
}
