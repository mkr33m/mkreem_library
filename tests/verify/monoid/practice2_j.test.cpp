// verification-helper: PROBLEM https://atcoder.jp/contests/practice2/tasks/practice2_j
#include "../../../DataStructure/Segtree.hpp"
#include "../../../Others/FastIO.hpp"

int main() {
    FastIO io;
    int n, q;
    if (!io.read(n, q)) return 1;
    std::vector<int> a(n);
    io.read(a);
    MaxSegtree<int> tree(a);
    while (q--) {
        int type, x, v;
        io.read(type, x, v);
        --x;
        if (type == 1) tree.set(x, v);
        else if (type == 2) io.write(tree.prod(x, v));
        else io.write(tree.max_right(x, [v](int y) { return y < v; }) + 1);
    }
}
