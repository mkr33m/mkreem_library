// verification-helper: PROBLEM https://judge.yosupo.jp/problem/exp_of_formal_power_series_sparse
#include <numeric>
#include <utility>
#include <vector>
#include "../../../Math/ModInt.hpp"
#include "yosupo_io.hpp"

int main() {
    const int n = io::in.read(), k = io::in.read();
    using Mint = StaticModInt<998244353>;
    std::vector<std::pair<int, Mint>> terms(k);
    for (auto& [j, a] : terms) {
        j = io::in.read();
        a = Mint::raw(io::in.read()) * j;
    }
    std::vector<Mint> indices(n - 1);
    std::iota(indices.begin(), indices.end(), Mint(1));
    const auto inv = batch_inv(indices);
    std::vector<Mint> g(n);
    g[0] = 1;
    // g' = f' g
    for (int i = 1; i < n; ++i) {
        // k <= 10 なので 10 * (998244353 - 1)^2 < 2^64。剰余は最後にまとめる。
        unsigned long long sum = 0;
        for (const auto& [j, a] : terms) {
            if (j > i) break;
            sum += 1ULL * a.val() * g[i - j].val();
        }
        g[i] = Mint(sum) * inv[i - 1];
    }

    for (int i = 0; i < n; ++i) {
        io::out.write(g[i].val(), i + 1 == n ? '\n' : ' ');
    }
}
