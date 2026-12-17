// verification-helper: PROBLEM https://atcoder.jp/contests/dp/tasks/dp_u
#include "../../../Others/macros.hpp"
#include <iostream>
#include <vector>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n;
    std::cin >> n;
    std::vector<std::vector<ll>> a(n, std::vector<ll>(n));
    for (auto& row : a) for (ll& x : row) std::cin >> x;

    const int full = (1 << n) - 1;
    std::vector<ll> score(full + 1), dp(full + 1);
    // 空集合以外の mask を昇順に処理する。
    for_proper_subset(missing, full) {
        const ll mask = full ^ missing, rest = mask & (mask - 1);
        const int i = __builtin_ctzll(mask);
        score[mask] = score[rest];
        for (ll t = rest; t; t &= t - 1) score[mask] += a[i][__builtin_ctzll(t)];

        // i の属するグループ以外を t とする。t = 0 は初期値で扱う。
        dp[mask] = score[mask];
        for_nonempty_subset(t, rest) chmax(dp[mask], dp[t] + score[mask ^ t]);
    }
    std::cout << dp[full] << '\n';
}
