// verification-helper: PROBLEM https://judge.yosupo.jp/problem/binomial_coefficient_prime_mod
#include <algorithm>
#include <vector>
#include "../../../Math/ModInt.hpp"
#include "yosupo_io.hpp"

int main() {
    int t = io::in.read();
    const int mod = io::in.read();
    using Mint = DynamicModInt<>;
    Mint::set_mod(mod);

    std::vector<Mint> fact{1};
    fact.reserve(std::min(mod, 10'000'000));
    // 分子・分母・逆元の配列を計 36 KiB に抑える。
    constexpr int block = 3072;
    std::vector<Mint> num, den;
    while (t) {
        const int size = std::min(t, block);
        t -= size;
        num.resize(size);
        den.resize(size);
        for (int i = 0; i < size; ++i) {
            const int n = io::in.read(), k = io::in.read();
            if (k > n) {
                num[i] = 0;
                den[i] = 1;
                continue;
            }
            int j = static_cast<int>(fact.size());
            if (n >= j) fact.resize(n + 1);
            // (j - 1)! に掛ける積を先に作り、階乗同士の依存を 4 項ごとにする。
            for (; j + 3 <= n; j += 4) {
                const Mint base = fact[j - 1];
                const Mint a = Mint::raw(j), c = Mint::raw(j + 2);
                const Mint ab = 1ULL * j * (j + 1);
                const Mint cd = 1ULL * (j + 2) * (j + 3);
                fact[j] = base * a;
                fact[j + 1] = base * ab;
                fact[j + 2] = base * (ab * c);
                fact[j + 3] = base * (ab * cd);
            }
            for (; j <= n; ++j) {
                fact[j] = fact[j - 1] * Mint::raw(j);
            }
            num[i] = fact[n];
            den[i] = fact[k] * fact[n - k];
        }
        const auto inv = batch_inv(den);
        for (int i = 0; i < size; ++i) io::out.write((num[i] * inv[i]).val());
    }
}
