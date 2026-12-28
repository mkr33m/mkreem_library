// verification-helper: PROBLEM https://judge.yosupo.jp/problem/binomial_coefficient_prime_mod
#include "../../../Math/BinomPrimeBatch.hpp"
#include "yosupo_io.hpp"

int main() {
    int t = io::in.read();
    const int p = io::in.read();
    ModInt::set_mod(p);
    const BinomPrimeBatch<ModInt> binom(std::min(p - 1, 9999999));
    std::vector<std::pair<int, int>> q;
    while (t) {
        const int count = std::min(16384, t);
        q.resize(count);
        io::in.queries(q);
        io::out.write_many(binom.comb(q));
        t -= count;
    }
}
