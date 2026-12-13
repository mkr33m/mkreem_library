// verification-helper: PROBLEM https://atcoder.jp/contests/abc202/tasks/abc202_d
#include <iostream>
#include "../../../Math/Binom.hpp"

int main() {
    int a, b;
    long long k;
    std::cin >> a >> b >> k;
    const Binom c(a + b);
    while (a + b) {
        auto count = c(a + b - 1, a - 1);
        if (k <= count) {
            std::cout << 'a';
            --a;
        } else {
            std::cout << 'b';
            --b;
            k -= count;
        }
    }
    std::cout << '\n';
}
