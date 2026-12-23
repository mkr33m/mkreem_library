// verification-helper: PROBLEM https://judge.yosupo.jp/problem/range_kth_smallest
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
    for (auto& [l, r, k] : queries) io.read(l, r, k);
    for (int x : wm.kth_smallest_batch(queries)) io.write(x);
}
