// verification-helper: PROBLEM https://judge.yosupo.jp/problem/static_range_frequency
#include "../../../Algorithm/OccurrenceIndex.hpp"
#include "../../../Others/FastIO.hpp"
#include <vector>

int main() {
    FastIO io;
    int n, q;
    if (!io.read(n, q)) return 1;
    std::vector<int> a(n);
    if (!io.read(a)) return 1;
    const OccurrenceIndex idx(a);
    while (q--) {
        int l, r, x;
        if (!io.read(l, r, x)) return 1;
        io.write(idx.count(l, r, x));
    }
}
