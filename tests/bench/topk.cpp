// g++ -std=c++17 -O3 -DNDEBUG tests/bench/topk.cpp -o /tmp/topk-bench
// 旧版のみを測るには -DTOPK_LEGACY_HEADER='"/path/to/old/TopkSumStructure.hpp"' を追加。
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <random>
#include <utility>
#include <vector>
#ifdef TOPK_LEGACY_HEADER
#include TOPK_LEGACY_HEADER
#else
#include "../../DataStructure/TopkSumStructure.hpp"
#endif

using Values = std::vector<long long>;
using Hash = std::uint64_t;
constexpr int q = 200000, k = 1000, width = 10000;

// 入力と初期状態の生成を除外する。最初の1回はウォームアップ。
template <class Init, class Run>
Hash measure(const char* name, Init init, Run run) {
    double ms[5];
    Hash reference = 0;
    for (int t = -1; t < 5; ++t) {
        auto st = init();
        const auto begin = std::chrono::steady_clock::now();
        Hash h = run(st);
        const auto end = std::chrono::steady_clock::now();
        if (t == -1) reference = h;
        else {
            if (h != reference) std::abort();
            ms[t] = std::chrono::duration<double, std::milli>(end - begin).count();
        }
    }
    std::sort(ms, ms + 5);
    std::printf("%-20s %8.3f ms  %llu\n", name, ms[2], (unsigned long long)reference);
    return reference;
}

using Dynamic = MinTopkSum<long long>;

void additions(const char* name, const Values& a) {
    auto run = [&](auto& st) {
        Hash h = 1;
        for (int i = 0; i < q; ++i) {
            st.insert(a[i]);
            h = h * 31 + Hash(st.sum());
        }
        return h;
    };
    const Hash h = measure(name, [] { return Dynamic(k); }, run);
#ifndef TOPK_LEGACY_HEADER
    if (h != measure("  static", [] { return StaticMinTopkSum<long long>(k); }, run))
        std::abort();
#else
    (void)h;
#endif
}

void updates(const char* name, const Values& a, const std::vector<int>& index) {
    auto init = [&] {
        Dynamic st(k);
        for (int i = 0; i < width; ++i) st.insert(a[i]);
        return std::make_pair(std::move(st), Values(a.begin(), a.begin() + width));
    };
    Hash h = measure(name, init, [&](auto& state) {
        auto& [st, values] = state;
        Hash result = 1;
        for (int i = 0; i < q; ++i) {
            auto& old = values[index[i]];
            const auto x = a[width + i];
#ifdef TOPK_LEGACY_HEADER
            st.erase(old);
            st.insert(x);
#else
            st.replace(old, x);
#endif
            old = x;
            result = result * 31 + Hash(st.sum());
        }
        return result;
    });
#ifndef TOPK_LEGACY_HEADER
    auto indexed = [&] {
        return IndexedMinTopkSum<long long>(Values(a.begin(), a.begin() + width), k);
    };
    Hash other = measure("  indexed", indexed, [&](auto& st) {
        Hash result = 1;
        for (int i = 0; i < q; ++i) {
            st.set(index[i], a[width + i]);
            result = result * 31 + Hash(st.sum());
        }
        return result;
    });
    if (h != other) std::abort();
#else
    (void)h;
#endif
}

int main() {
    std::mt19937_64 rng(42);
    Values rnd(q + width), asc(q + width), desc(q + width);
    std::vector<int> point(q), window(q);
    for (int i = 0; i < q + width; ++i) {
        rnd[i] = std::uniform_int_distribution<long long>(-1000000000LL, 1000000000LL)(rng);
        asc[i] = i;
        desc[i] = q + width - i;
    }
    for (int i = 0; i < q; ++i) {
        point[i] = std::uniform_int_distribution<int>(0, width - 1)(rng);
        window[i] = i % width;
    }
    additions("insert random", rnd);
    additions("insert increasing", asc);
    additions("insert decreasing", desc);
    additions("insert equal", Values(q, 42));
    updates("slide random", rnd, window);
    updates("slide increasing", asc, window);
    updates("point random", rnd, point);
}
