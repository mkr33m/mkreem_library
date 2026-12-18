// verification-helper: PROBLEM https://atcoder.jp/contests/abc263/tasks/abc263_c
#include <iostream>
#include "../../../Algorithm/next_combination.hpp"

int main() {
    int k, n;
    std::cin >> k >> n;
    auto a = first_combination(n, k);
    do {
        for (int i = 0; i < k; ++i) std::cout << a[i] + 1 << (i + 1 == k ? '\n' : ' ');
    } while (next_combination(a, n));
}
