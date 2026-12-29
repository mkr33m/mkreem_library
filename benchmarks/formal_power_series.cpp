// g++ -std=c++17 -O3 -DNDEBUG -I. benchmarks/formal_power_series.cpp
#include "Math/FormalPowerSeries.hpp"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <random>

using F = FPS<>;
using Clock = std::chrono::steady_clock;

// 同じ畳み込みで、各段の積を全て作ってから切り詰める比較用 Newton 法。
F baseline(const F& f) {
    F g{f[0].inv()};
    const int n = int(f.size());
    for (int m = 1; m < n; m *= 2) {
        const int k = std::min(m, n - m);
        F e = (f.pre(m + k) * g >> m).pre(k);
        F t = g * e;
        for (int i = 0; i < k; ++i) g.push_back(-t[i]);
    }
    return g;
}

template<class Fn>
F measure(const char* name, Fn fn) {
    std::vector<double> ms;
    F answer;
    for (int r = 0; r < 6; ++r) {
        auto begin = Clock::now();
        F a = fn();
        auto end = Clock::now();
        if (r == 0) answer = std::move(a);
        else {
            if (a != answer) std::abort();
            ms.push_back(std::chrono::duration<double, std::milli>(end - begin).count());
        }
    }
    std::sort(ms.begin(), ms.end());
    std::printf("fps %-13s n=%zu  median %.3f ms  min %.3f ms  last %u\n",
                name, answer.size(), ms[2], ms[0], answer.back().val());
    return answer;
}

int main() {
    std::mt19937 rng(35701);
    F f(500000);
    for (auto& x : f) x = rng();
    f[0] = 1;
    F ref = measure("full products", [&] { return baseline(f); });
    if (measure("inv", [&] { return f.inv(); }) != ref) return 1;
    F l = measure("log", [&] { return f.log(); });
    if (measure("exp", [&] { return l.exp(); }) != f) return 1;
    F s = measure("sqrt", [&] { return std::move(f.sqrt().value()); });
    if (s.mul_trunc(s, int(f.size())) != f) return 1;
    measure("pow", [&] { return f.pow(1000000000000000000LL); });
    measure("taylor_shift", [&] { return f.taylor_shift(12345); });
    measure("pow(8)", [&] { return f.pow(8); });
    F border = f.pre(262145);
    measure("inv near 2^k", [&] { return border.inv(); });
    F a(f.size());
    a[1] = 17;
    a[5] = 6;
    a[7] = 3;
    measure("sparse exp", [&] { return a.exp(); });
    std::vector<F> polys(100000, F{1, 2});
    F expected = measure("product", [&] { return F::product(polys); });
    F streamed = measure("streaming", [&] {
        F::Product acc;
        for (const F& p : polys) acc.push(p);
        return acc.finish();
    });
    if (expected != streamed) return 1;
    F divisor(f.begin(), f.begin() + 250001);
    F rem = measure("remainder", [&] { return f % divisor; });
    if (f / divisor * divisor + rem != f) return 1;
}
