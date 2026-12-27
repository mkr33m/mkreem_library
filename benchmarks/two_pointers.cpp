// g++ -std=c++17 -O3 -DNDEBUG benchmarks/two_pointers.cpp -o tp && ./tp
#include "../Algorithm/TwoPointers.hpp"
#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <iostream>
#include <random>

using namespace std;

template<class Hand, class Library>
static void compare(const char* name, Hand hand, Library library) {
    using Clock = chrono::steady_clock;
    vector<double> times[2];
    const auto answer = hand();
    auto measure = [&](int id, auto run) {
        auto start = Clock::now();
        auto result = run();
        auto end = Clock::now();
        if (result != answer) abort();
        times[id].push_back(chrono::duration<double, milli>(end - start).count());
    };
    for (int i = 0; i < 11; ++i) {
        if (i & 1) measure(0, hand);
        measure(1, library);
        if (!(i & 1)) measure(0, hand);
    }
    for (auto& t : times) sort(t.begin(), t.end());
    cout << name << " hand " << times[0][5] << " ms, library " << times[1][5] << " ms\n";
}

int main() {
    mt19937 rng(283);
    constexpr int n = 1000000;
    vector<int> a(n);
    for (auto& x : a) x = int(rng() % 10000);
    for (int bound : {3000, 1000000}) {
        compare(bound == 3000 ? "sum (short)" : "sum (long)", [&] {
            long long count = 0;
            int sum = 0, r = 0;
            for (int l = 0; l < n; ++l) {
                while (r < n && sum + a[r] <= bound) sum += a[r++];
                count += r - l;
                if (l < r) sum -= a[l];
                else ++r;
            }
            return count;
        }, [&] {
            int sum = 0;
            return count_subarrays(n, [&](int i) { return sum + a[i] <= bound; },
                [&](int i) { sum += a[i]; }, [&](int i) { sum -= a[i]; });
        });
    }
    // 同じ圧縮と右端列の確保を両方で計測する。
    constexpr int k = 1000;
    compare("at most k", [&] {
        auto id = compress(a);
        vector<int> right(n), freq(n);
        int kinds = 0, r = 0;
        for (int l = 0; l < n; ++l) {
            while (r < n && (kinds < k || freq[id[r]])) {
                if (!freq[id[r++]]++) ++kinds;
            }
            right[l] = r;
            if (!--freq[id[l]]) --kinds;
        }
        return right;
    }, [&] { return max_right_at_most_k(a, k); });
    compare("distinct", [&] {
        auto id = compress(a);
        vector<int> right(n), freq(n);
        int r = 0;
        for (int l = 0; l < n; ++l) {
            while (r < n && !freq[id[r]]) ++freq[id[r++]];
            right[l] = r;
            --freq[id[l]];
        }
        return right;
    }, [&] { return max_right_distinct(a); });
}
