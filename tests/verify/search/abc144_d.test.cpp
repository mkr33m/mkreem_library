// verification-helper: PROBLEM https://atcoder.jp/contests/abc144/tasks/abc144_d
// verification-helper: ERROR 1e-6
#include <cassert>
#include <cmath>
#include <iomanip>
#include <iostream>
#include "../../../Algorithm/exponential_search.hpp"
#include "../../../Math/root_finding.hpp"

int main() {
    long double a, b, x;
    std::cin >> a >> b >> x;
    auto volume = [&](long double slope) {
        if (slope * a <= b) return a * a * (b - a * slope / 2);
        return a * b * b / (2 * slope);
    };
    auto upper = exponential_search_real(0.L, [&](long double s) { return volume(s) < x; });
    assert(upper);
    auto slope = inverse_monotone(0.L, *upper, volume, x);
    auto root = find_root(0.L, *upper, [&](long double s) { return volume(s) - x; });
    assert(slope && root && std::abs(*slope - *root) < 1e-9L);
    std::cout << std::fixed << std::setprecision(15) << std::atan(*slope) * 180 / std::acos(-1.L) << '\n';
}
