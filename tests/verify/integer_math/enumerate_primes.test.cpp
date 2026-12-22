// verification-helper: PROBLEM https://judge.yosupo.jp/problem/enumerate_primes
#include <iostream>
#include "../../../Math/is_prime.hpp"

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n, a, b;
    std::cin >> n >> a >> b;
    const IsPrime sieve(n);
    const int count = sieve.count();
    const auto& primes = sieve.get_primes();
    std::cout << count << ' ' << (count + a - 1 - b) / a << '\n';
    for (int i = b; i < count; i += a) {
        if (i != b) std::cout << ' ';
        std::cout << primes[i];
    }
    std::cout << '\n';
}
