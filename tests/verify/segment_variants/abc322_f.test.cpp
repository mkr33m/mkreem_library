// verification-helper: PROBLEM https://atcoder.jp/contests/abc322/tasks/abc322_f
#include "../../../DataStructure/LazySegtree.hpp"
#include <iostream>
#include <string>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n, q;
    std::string s;
    std::cin >> n >> q >> s;
    RangeFlip seg(s);
    while (q--) {
        int type, l, r;
        std::cin >> type >> l >> r;
        if (type == 1) seg.flip(l - 1, r);
        else std::cout << seg.longest(l - 1, r) << '\n';
    }
}
