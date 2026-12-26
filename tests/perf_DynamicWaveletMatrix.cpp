// g++ -std=c++17 -O3 -DNDEBUG tests/perf_DynamicWaveletMatrix.cpp -o dwm
// ./dwm で愚直比較、./dwm --bench で構築と各操作を個別に計測。
// ./dwm --mixed で 50 万要素の構築と set・count の交互実行を計測。
#include "../DataStructure/DynamicWaveletMatrix.hpp"

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <iostream>
#include <limits>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
void check(bool ok) {
    if (!ok) throw std::logic_error("DynamicWaveletMatrix mismatch");
}

template <class T>
void regression() {
    std::mt19937_64 rng(51673);
    constexpr T lo = std::numeric_limits<T>::lowest(), hi = std::numeric_limits<T>::max();
    DynamicWaveletMatrix<T> wm;
    // 段ごとの分割が不要な列、0 側・1 側に偏る列、全幅の乱数列を交互に再構築する。
    for (int n : {0, 1, 63, 64, 65, 511, 512, 513, 1024, 1025, 4097}) {
        for (int mode = 0; mode < 6; ++mode) {
            std::vector<T> a(n);
            for (T& x : a) {
                if (mode == 0) x = hi;
                if (mode == 1) x = T(rng());
                if (mode == 2) x = rng() % 10 ? lo : T(rng());
                if (mode == 3) x = rng() % 10 ? hi : T(rng());
                if (mode == 4) x = T(rng() & 1);
                if (mode == 5) x = rng() & 1 ? T(0) : T(hi / 2 + 1);
            }
            wm.build(a);
            check(wm.size() == n && wm.count(0, 0, lo) == 0);
            for (int i = 0; i < n; ++i) check(wm[i] == a[i]);
            for (int t = 0; t < 60; ++t) {
                int m = int(a.size());
                const int i = int(rng() % (m + 1));
                const T x = t % 7 == 0 ? hi : t % 7 == 1 ? lo : T(rng());
                if (t % 3 == 0 || i == m) {
                    wm.insert(i, x);
                    a.insert(a.begin() + i, x);
                } else if (t % 3 == 1) {
                    check(wm.erase(i) == a[i]);
                    a.erase(a.begin() + i);
                } else {
                    wm.set(i, x);
                    a[i] = x;
                }
                m = int(a.size());
                check(wm.size() == m);
                if (!m) continue;
                int l = int(rng() % m), r = int(rng() % m);
                if (l > r) std::swap(l, r);
                ++r;
                if (t % 4 == 0) r = l + 1;
                if (t % 4 == 1) l = 0;
                if (t % 4 == 2) r = m;
                check(wm[l] == a[l]);
                check(wm.count(l, r, a[l]) == std::count(a.begin() + l, a.begin() + r, a[l]));
                check(wm.count_lt(l, r, x) == std::count_if(a.begin() + l, a.begin() + r,
                      [&](T y) { return y < x; }));
                std::vector<T> b(a.begin() + l, a.begin() + r);
                const int k = int(rng() % b.size());
                std::nth_element(b.begin(), b.begin() + k, b.end());
                check(wm.kth_smallest(l, r, k) == b[k]);
            }
        }
    }
}

void bench(bool skewed, bool mixed) {
    const int n = mixed ? 500000 : 100000, q = mixed ? 100000 : 30000;
    std::mt19937 rng(95731);
    // 30 bit 一様乱数と、同じ乱数の約 90% を 0 に置き換えた列で操作位置を揃える。
    auto value = [&]() {
        const int x = int(rng() & ((1u << 30) - 1));
        const bool common = rng() % 10 != 0;
        return skewed && common ? 0 : x;
    };
    std::vector<int> a(n);
    for (int& x : a) x = value();
    struct Query { int l, r, k, i, x; };
    std::vector<Query> queries(q);
    for (int t = 0; t < q; ++t) {
        int l = int(rng() % n), r = int(rng() % n);
        if (l > r) std::swap(l, r);
        ++r;
        const int k = mixed ? 0 : int(rng() % (r - l));
        const int i = int(rng() % n), x = value();
        queries[t] = {l, r, k, i, mixed && t % 4 == 1 ? a[l] : x};
    }
    using Clock = std::chrono::steady_clock;
    auto measure = [&](const char* name, auto run) {
        const auto start = Clock::now();
        const auto result = run();
        const auto elapsed = Clock::now() - start;
        std::cout << (skewed ? "skewed " : "uniform ") << name << ' '
                  << std::chrono::duration<double, std::milli>(elapsed).count()
                  << " ms " << result << '\n';
    };
    DynamicWaveletMatrix<int> wm;
    measure("build", [&] {
        wm.build(a);
        return wm.size();
    });
    if (mixed) {
        measure("set+count", [&] {
            std::uint64_t sum = 0;
            for (int t = 0; t < q; ++t) {
                const auto& e = queries[t];
                if (t % 2 == 0) wm.set(e.i, e.x);
                else sum += wm.count(e.l, e.r, e.x);
            }
            return sum;
        });
        return;
    }
    measure("count", [&] {
        std::uint64_t sum = 0;
        for (const auto& e : queries) sum += wm.count(e.l, e.r, e.i % 2 ? a[e.l] : e.x);
        return sum;
    });
    measure("kth", [&] {
        std::uint64_t sum = 0;
        for (const auto& e : queries) sum += wm.kth_smallest(e.l, e.r, e.k);
        return sum;
    });
    measure("set", [&] {
        for (const auto& e : queries) wm.set(e.i, e.x);
        return wm.size();
    });
    for (const auto& e : queries) a[e.i] = e.x;
    for (int i = 0; i < n; i += 997) check(wm[i] == a[i]);
    measure("erase+insert", [&] {
        std::uint64_t sum = 0;
        for (const auto& e : queries) {
            sum += wm.erase(e.i);
            wm.insert(e.l, e.x);
        }
        return sum;
    });
}
} // namespace

int main(int argc, char** argv) {
    const std::string mode = argc == 2 ? argv[1] : "";
    if (mode == "--bench" || mode == "--mixed") {
        bench(false, mode == "--mixed");
        bench(true, mode == "--mixed");
    } else {
        regression<std::int8_t>();
        regression<int>();
        regression<std::uint64_t>();
    }
}
