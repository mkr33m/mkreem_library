// verification-helper: PROBLEM https://atcoder.jp/contests/abc193/tasks/abc193_e
#include <algorithm>
#include <climits>
#include <iostream>
#include "../../../Math/crt.hpp"

int main() {
    int t;
    std::cin >> t;
    while (t--) {
        long long x, y, p, q;
        std::cin >> x >> y >> p >> q;
        long long ans = LLONG_MAX;
        auto check = [&](long long a, long long b) {
            const auto [time, period] = math::crt(a, 2 * (x + y), b, p + q);
            if (period) ans = std::min(ans, time);
        };
        // 最初に重なる時刻は、停車開始か起床のどちらか。
        for (long long j = 0; j < q; ++j) check(x, p + j);
        for (long long i = 1; i < y; ++i) check(x + i, p);
        if (ans == LLONG_MAX) std::cout << "infinity\n";
        else std::cout << ans << '\n';
    }
}
