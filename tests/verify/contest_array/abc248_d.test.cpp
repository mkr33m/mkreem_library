// verification-helper: PROBLEM https://atcoder.jp/contests/abc248/tasks/abc248_d
#include "../../../Algorithm/Array.hpp"
#include "../../../Others/FastIO.hpp"
#include <vector>

int main() {
    FastIO io;
    int n;
    if (!io.read(n)) return 1;
    std::vector<int> a(n);
    if (!io.read(a)) return 1;
    const OccurrenceIndex idx(a);
    int q;
    if (!io.read(q)) return 1;
    while (q--) {
        int l, r, x;
        if (!io.read(l, r, x)) return 1;
        io.write(idx.count(l - 1, r, x));
    }
}
