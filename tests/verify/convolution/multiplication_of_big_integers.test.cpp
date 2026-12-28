// verification-helper: PROBLEM https://judge.yosupo.jp/problem/multiplication_of_big_integers
#include "../../../Math/convolution.hpp"
#include <algorithm>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

std::vector<long long> digits(const std::string& s) {
    const int first = s[0] == '-';
    std::vector<long long> a;
    for (int end = int(s.size()); end > first; end -= 6) {
        int x = 0;
        for (int i = std::max(first, end - 6); i < end; ++i)
            x = 10 * x + (s[i] - '0');
        a.push_back(first ? -x : x);
    }
    return a;
}

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    std::cout << std::setfill('0');
    int t;
    std::cin >> t;
    while (t--) {
        std::string a, b;
        std::cin >> a >> b;
        // 最大 333334 項。繰り上がりを含めても絶対値は 2^59 未満。
        auto c = ::convolution_ll(digits(a), digits(b));
        if (c.back() < 0) {
            std::cout << '-';
            for (auto& x : c) x = -x;
        }
        long long carry = 0;
        for (auto& x : c) {
            x += carry;
            carry = x / 1000000;
            x %= 1000000;
        }
        if (carry) c.push_back(carry);
        while (c.size() > 1 && c.back() == 0) c.pop_back();
        std::cout << c.back();
        for (int i = int(c.size()) - 2; i >= 0; --i)
            std::cout << std::setw(6) << c[i];
        std::cout << '\n';
    }
}
