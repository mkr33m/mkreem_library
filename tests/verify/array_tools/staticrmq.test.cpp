// verification-helper: PROBLEM https://judge.yosupo.jp/problem/staticrmq
#include <algorithm>
#include "../../../Others/FastIO.hpp"
#include <vector>
#include "../../../DataStructure/SparseTable.hpp"

int main() {
    FastIO io;
    int n, q;
    if (!io.read(n, q)) return 0;
    std::vector<int> a(n);
    for (int& x : a) io.read(x);
    SparseTable<int> st(std::move(a));
    while (q--) {
        int l, r;
        if (!io.read(l, r)) return 1;
        io.write(st.prod(l, r));
    }
}
