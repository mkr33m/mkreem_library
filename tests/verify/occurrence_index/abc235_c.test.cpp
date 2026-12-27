// verification-helper: PROBLEM https://atcoder.jp/contests/abc235/tasks/abc235_c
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
        int x, k;
        if (!io.read(x, k)) return 1;
        int i = idx.kth(x, k - 1);
        io.write(i == -1 ? -1 : i + 1);
    }
}
