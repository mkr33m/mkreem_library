// verification-helper: PROBLEM https://judge.yosupo.jp/problem/factorize
#include <iostream>
#include <vector>
#include "../../../Math/prime_factorize_vector.hpp"

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int q;
    std::cin >> q;
    std::vector<std::pair<long long, int>> factors;
    factors.reserve(15);
    while (q--) {
        long long n;
        std::cin >> n;
        prime_factorize_into(n, factors);
        int count = 0;
        for (auto [p, e] : factors) count += e;
        std::cout << count;
        for (auto [p, e] : factors)
            for (int i = 0; i < e; ++i) std::cout << ' ' << p;
        std::cout << '\n';
    }
}
