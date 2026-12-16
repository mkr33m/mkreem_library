// verification-helper: PROBLEM https://judge.yosupo.jp/problem/factorize
#include <iostream>
#include "../../../Math/prime_factorize_vector.hpp"

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int q;
    std::cin >> q;
    while (q--) {
        long long n;
        std::cin >> n;
        auto factors = prime_factorize_vector(n);
        int count = 0;
        for (auto [p, e] : factors) count += e;
        std::cout << count;
        for (auto [p, e] : factors)
            for (int i = 0; i < e; ++i) std::cout << ' ' << p;
        std::cout << '\n';
    }
}
