// verification-helper: PROBLEM https://judge.yosupo.jp/problem/convolution_mod_1000000007
#include "../../../Math/convolution.hpp"
#include "../../../Others/FastIO.hpp"
#include <vector>

int main() {
    FastIO io;
    int n, m;
    if (!io.read(n, m)) return 1;
    std::vector<unsigned> a(n), b(m);
    if (!io.read(a, b)) return 1;
    io.write_range(::convolution<1000000007>(a, b));
}
