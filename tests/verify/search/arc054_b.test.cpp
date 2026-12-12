// verification-helper: PROBLEM https://atcoder.jp/contests/arc054/tasks/arc054_b
// verification-helper: ERROR 1e-8
#include <cassert>
#include <cmath>
#include <iomanip>
#include <iostream>
#include "../../../Algorithm/golden_section_search.hpp"
#include "../../../Algorithm/ternary_search.hpp"

int main() {
    long double p;
    std::cin >> p;
    auto time = [&](long double t) { return t + p * std::exp2(-t / 1.5L); };
    // t = 100 では残りの計算時間が 1 年未満になり、以降は増加する。
    auto best = golden_section_search(0.L, 100.L, time);
    assert(std::abs(best.second - ternary_search(0.L, 100.L, time).second) < 1e-9L);
    std::cout << std::fixed << std::setprecision(15) << best.second << '\n';
}
