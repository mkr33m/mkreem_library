// verification-helper: PROBLEM https://judge.yosupo.jp/problem/binomial_coefficient_prime_mod
#include <algorithm>
#include <vector>
#include "../../../Math/ModInt.hpp"
#include "yosupo_io.hpp"

int main() {
    const int t = io::in.read(), mod = io::in.read();
    using Mint = DynamicModInt<>;
    Mint::set_mod(mod);
    std::vector<Mint> fact{1};
    fact.reserve(std::min(mod, 10'000'000));
    std::vector<Mint> num(t), den(t, 1);
    for (int i = 0; i < t; ++i) {
        const int n = io::in.read(), k = io::in.read();
        if (k > n) continue;
        for (int j = static_cast<int>(fact.size()); j <= n; ++j) {
            fact.push_back(fact.back() * Mint::raw(j));
        }
        num[i] = fact[n];
        den[i] = fact[k] * fact[n - k];
    }
    const auto inv = batch_inv(den);
    for (int i = 0; i < t; ++i) {
        io::out.write((num[i] * inv[i]).val());
    }
}
