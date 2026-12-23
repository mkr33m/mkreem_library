// verification-helper: PROBLEM https://judge.yosupo.jp/problem/static_range_frequency
#include "fast_io.hpp"
#include <tuple>
#include <vector>
#include "../../../DataStructure/WaveletMatrix.hpp"

int main() {
    WaveletIO io;
    int n, q;
    io.read(n, q);
    std::vector<int> a(n);
    for (int& x : a) io.read(x);
    CompressedWaveletMatrix<int> wm(a);
    std::vector<std::tuple<int, int, int>> queries(q);
    for (auto& [l, r, x] : queries) io.read(l, r, x);
    for (int count : wm.count_batch(queries)) io.write(count);
}
