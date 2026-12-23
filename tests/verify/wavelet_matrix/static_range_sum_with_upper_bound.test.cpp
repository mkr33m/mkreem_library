// verification-helper: PROBLEM https://judge.yosupo.jp/problem/static_range_sum_with_upper_bound
#include "fast_io.hpp"
#include <tuple>
#include <vector>
#include "../../../DataStructure/WaveletMatrixSum.hpp"

int main() {
    WaveletIO io;
    int n, q;
    io.read(n, q);
    std::vector<int> a(n);
    for (int& x : a) io.read(x);
    WaveletMatrixSum<int> wm(a);
    std::vector<std::tuple<int, int, int>> queries(q);
    for (auto& [l, r, x] : queries) io.read(l, r, x);
    for (auto [count, sum] : wm.count_sum_le_batch(queries)) {
        io.write(count, ' ');
        io.write(sum);
    }
}
