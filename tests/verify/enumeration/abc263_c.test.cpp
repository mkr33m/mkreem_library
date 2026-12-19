// verification-helper: PROBLEM https://atcoder.jp/contests/abc263/tasks/abc263_c
#include <iostream>
#include "../../../Algorithm/combinatorial_enumeration.hpp"

int main() {
    int k, n;
    std::cin >> k >> n;
    auto a = first_combination(n, k);
    do {
        // 公開サンプルの各行は末尾にも空白を含む。
        for (int x : a) std::cout << x + 1 << ' ';
        std::cout << '\n';
    } while (next_combination(a, n));
}
