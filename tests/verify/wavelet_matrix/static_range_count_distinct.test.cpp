// verification-helper: PROBLEM https://judge.yosupo.jp/problem/static_range_count_distinct
#include "fast_io.hpp"
#include <utility>
#include <vector>
#include "../../../DataStructure/WaveletMatrix.hpp"

int main() {
    WaveletIO io;
    int n, q;
    io.read(n, q);
    std::vector<int> a(n);
    for (int& x : a) io.read(x);
    RangeDistinct<int> distinct(a);
    std::vector<std::pair<int, int>> queries(q);
    for (auto& [l, r] : queries) io.read(l, r);
    for (int x : distinct.count_batch(queries)) io.write(x);
}
