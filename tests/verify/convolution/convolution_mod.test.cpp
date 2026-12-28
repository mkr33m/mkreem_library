// verification-helper: PROBLEM https://judge.yosupo.jp/problem/convolution_mod
#include "../../../Math/convolution.hpp"
#include "../../../Others/FastIO.hpp"

int main() {
    FastIO io;
    io.try_map_input();
    int n, m;
    if (!io.read(n, m)) return 1;
    ConvolutionWorkspace<> work(n, m);
    if (!io.read_n(work.a().data(), n) || !io.read_n(work.b().data(), m)) return 1;
    const auto c = work.multiply_reduced();
    io.write_padded(c.data(), c.size(), 9);
}
