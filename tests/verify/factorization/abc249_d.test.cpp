// verification-helper: PROBLEM https://atcoder.jp/contests/abc249/tasks/abc249_d
#include <iostream>
#include <vector>
#include "../../../Math/osa_k.hpp"

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n;
    std::cin >> n;
    constexpr int limit = 200000;
    std::vector<int> freq(limit + 1);
    for (int i = 0; i < n; ++i) {
        int x;
        std::cin >> x;
        ++freq[x];
    }

    osa_k table(limit);
    long long ans = 0;
    std::vector<long long> d;
    for (int x = 1; x <= limit; ++x) {
        if (!freq[x]) continue;
        // 昇順の両端から順に掛けると積が x になる。
        table.enum_divisors_into(x, d);
        for (std::size_t i = 0; i < d.size(); ++i)
            ans += 1LL * freq[x] * freq[d[i]] * freq[d[d.size() - 1 - i]];
    }
    std::cout << ans << '\n';
}
