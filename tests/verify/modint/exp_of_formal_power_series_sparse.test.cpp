// verification-helper: PROBLEM https://judge.yosupo.jp/problem/exp_of_formal_power_series_sparse
#include <algorithm>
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

    std::vector<Mint> g(n), indices;
    g[0] = 1;
    io::out.write(1, n == 1 ? '\n' : ' ');
    constexpr int block = 4096;
    int count = 0;
    for (int l = 1; l < n; l += block) {
        const int r = std::min(n, l + block);
        // g' = f' g。最大 10 項の積和は 64 bit に収まる。
        if (!k || terms[0].first >= block) {
            // 全参照先が前のブロックまでに確定。非零の積和のみ割り算する。
            unsigned long long sums[block] = {};
            for (auto [j, a] : terms) {
                for (int i = std::max(l, j); i < r; ++i)
                    sums[i - l] += 1ULL * g[i - j].val() * a.val();
            }
            indices.clear();
            for (int i = l; i < r; ++i) {
                if (sums[i - l]) indices.push_back(Mint::raw(i));
            }
            const auto inv = batch_inv(indices);
            for (int j = 0; j < int(indices.size()); ++j) {
                const int i = indices[j].val();
                g[i] = Mint(sums[i - l]) * inv[j];
            }
        } else {
            // 利用できる項数が変わる境界で区間を切る。
            indices.resize(r - l);
            std::iota(indices.begin(), indices.end(), Mint::raw(l));
            const auto inv = batch_inv(indices);
            for (int i = l; i < r;) {
                while (count < k && terms[count].first <= i) ++count;
                const int end = count == k ? r : std::min(r, terms[count].first);
                for (; i < end; ++i) {
                    unsigned long long sum = 0;
                    #pragma GCC unroll 10
                    for (int t = count - 1; t >= 0; --t) {
                        const auto [j, a] = terms[t];
                        sum += 1ULL * a.val() * g[i - j].val();
                    }
                    g[i] = Mint(sum) * inv[i - l];
                }
            }
        }
        int j = l;
        for (; j + 16 < r; j += 16) {
            unsigned any = 0;
            for (int i = j; i < j + 16; ++i) any |= g[i].val();
            if (!any) {
                io::out.zeros16();
            } else {
                for (int i = j; i < j + 16; ++i) io::out.write(g[i].val(), ' ');
            }
        }
        for (int i = j; i < r; ++i) io::out.write(g[i].val(), i + 1 == n ? '\n' : ' ');
    }
}
