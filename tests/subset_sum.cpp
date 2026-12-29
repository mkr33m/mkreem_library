#include "../Algorithm/SubsetSum.hpp"
#include <climits>
#include <cstdlib>
#include <random>
#include <stdexcept>
#include <vector>

using std::vector;
static void check(bool ok) { if (!ok) std::abort(); }

template<class T>
static void witness(const vector<T>& a, int t, bool possible) {
    check(subset_sum_exists(a, t) == possible);
    const auto ids = subset_sum_indices(a, t);
    check(ids.empty() == (!possible || t == 0));
    if (!possible) return;
    int last = -1;
    for (int i : ids) {
        check(last < i && i < int(a.size()) && static_cast<unsigned long long>(a[i]) <= unsigned(t));
        t -= int(a[i]);
        last = i;
    }
    check(t == 0);
}

template<class T = int>
static void verify(const vector<T>& a, int limit) {
    vector<bool> ok(limit + 1);
    for (int mask = 0; mask < (1 << a.size()); ++mask) {
        unsigned __int128 s = 0;
        for (int i = 0; i < int(a.size()); ++i)
            if (mask >> i & 1) s += a[i];
        if (s <= unsigned(limit)) ok[int(s)] = true;
    }
    const auto dp = subset_sum(a, limit);
    check(dp.size() == limit + 1);
    int best = 0, count = 0;
    for (int t = 0; t <= limit; ++t) {
        check(dp[t] == ok[t]);
        witness(a, t, ok[t]);
        if (ok[t]) best = t, ++count;
    }
    check(dp.count() == count && subset_sum_max(a, limit) == best);
}

template<class Error>
static void invalid(const vector<int>& a, int t) {
    auto rejects = [](auto f) {
        try { f(); } catch (const Error&) { return; }
        std::abort();
    };
    rejects([&] { subset_sum(a, t); });
    rejects([&] { subset_sum_exists(a, t); });
    rejects([&] { subset_sum_indices(a, t); });
    rejects([&] { subset_sum_max(a, t); });
}

int main() {
    for (int n = 0; n <= 5; ++n) {
        for (int m = 0; m < (1 << (2 * n)); ++m) {
            vector<int> a(n);
            for (int i = 0; i < n; ++i) a[i] = (m >> (2 * i)) & 3;
            verify(a, 3 * n + 1);
        }
    }
    for (int t : {0, 1, 62, 63, 64, 65, 127, 128, 129, 256})
        verify({0, 63, 1, 64, 128, 65, 64, INT_MAX}, t);
    verify<long long>({LLONG_MAX, 4, 1LL << 32, 1, LLONG_MAX}, 20);
    verify<unsigned long long>({ULLONG_MAX, 2, ULLONG_MAX, 8}, 20);
    verify<unsigned char>({200, 100, 100}, 320);
    std::mt19937 rng(12731);
    for (int rep = 0; rep < 400; ++rep) {
        vector<int> a(rng() % 13);
        for (int& x : a) x = int(rng() % (rep % 2 ? 12 : 180));
        verify(a, int(rng() % 300));
    }
    check(subset_sum_indices(vector<int>{3, 5, 7, 11}, 10) == vector<int>({0, 2}));
    verify({4, 4, 4, 1}, 11);
    // 17 の束を 1, 2, 4, 3 個に分けて複数の 64 bit 語をまたぐ。
    verify({17, 17, 17, 17, 17, 19, 17, 17, 17, 17, 17}, 189);
    verify({790, 808, 109, 0}, 1680);
    const vector<int> many(100000, 3);
    witness(many, 299997, true);
    witness(many, 300003, false);
    check(subset_sum_max(many, 299999) == 299997);
    check(subset_sum(many, 300000).count() == 100001);
    const vector<int> large{1000000000, 1000000000, 1000000000};
    witness(large, 2000000000, true);
    witness(large, INT_MAX - 1, false);
    check(subset_sum_max(large, INT_MAX - 1) == 2000000000);
    invalid<std::invalid_argument>({1, -1}, 0);
    invalid<std::invalid_argument>({1, -1}, 1);
    invalid<std::invalid_argument>({}, -1);
    invalid<std::length_error>({}, INT_MAX);
}
