// verification-helper: PROBLEM https://judge.yosupo.jp/problem/point_set_range_frequency
#include "fast_io.hpp"
#include <vector>
#include "../../../DataStructure/DynamicWaveletMatrix.hpp"

int main() {
    WaveletIO io;
    int n, q;
    io.read(n, q);
    std::vector<int> a(n);
    for (int& x : a) io.read(x);
    DynamicWaveletMatrix<int> wm(a);
    while (q--) {
        int type;
        io.read(type);
        if (type == 0) {
            int i, x;
            io.read(i, x);
            wm.set(i, x);
        } else {
            int l, r, x;
            io.read(l, r, x);
            io.write(wm.count(l, r, x));
        }
    }
}
