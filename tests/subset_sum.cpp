#include "../Algorithm/SubsetSum.hpp"
#include <climits>
#include <cstdlib>
#include <random>
#include <numeric>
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
        check(last < i && i < int(a.size()) && a[i] != 0 && static_cast<unsigned long long>(a[i]) <= unsigned(t));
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
        check(subset_sum_max(a, t) == best);
    }
    check(dp.count() == count && subset_sum_max(a, limit) == best);
}

template<class T = int>
static void compare_dp(const vector<T>& a, int limit) {
    vector<unsigned char> ok(limit + 1);
    ok[0] = 1;
    for (auto v : a) {
        if (!v || static_cast<unsigned long long>(v) > unsigned(limit)) continue;
        for (int s = limit; s >= int(v); --s) ok[s] |= ok[s - int(v)];
    }
    const auto dp = subset_sum(a, limit);
    check(dp.size() == limit + 1);
    int count = 0, best = 0;
    for (int t = 0; t <= limit; ++t) {
        check(dp[t] == bool(ok[t]));
        if (ok[t]) best = t, ++count;
        if (t == limit || t + 1 == limit || t == limit / 2 || t % 1024 == 63) {
            witness(a, t, ok[t]);
            check(subset_sum_max(a, t) == best);
        }
    }
    check(dp.count() == count);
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
    compare_dp<unsigned long long>({0, ULLONG_MAX, 64, 1, 10000, 1, 0, 65, 128}, 258);
    verify({6, 10, 21}, 32);
    verify({18, 30, 48}, 89);
    compare_dp({1, 2, 4, 8, 16, 32, 64, 129, 130, 257, 512, 513, 1024, 2047}, 4096);
    compare_dp({16385, 16385, 16385, 16385, 32767, 32768, 63, 64, 65}, 65537);
    check(subset_sum(vector<int>(1000, 500001), 1000000).count() == 2);
    witness(vector<int>{INT_MAX - 9, 7, 4, 0, INT_MAX}, INT_MAX - 2, true);
    for (int rep = 0; rep < 240; ++rep) {
        vector<int> a(30 + rng() % 35);
        int sum = 0;
        for (int& v : a) {
            v = rep % 2 ? int(rng() % 256) : 64 * int(rng() % 5) + int(rng() % 3);
            sum += v;
        }
        const int t = rep % 3 ? sum - int(rng() % 260) : sum / 2;
        if (t > 0) compare_dp(a, t);
    }
    verify({9, 10, 9, 10, 8, 10, 9, 10, 8, 10, 10, 10}, 53);
    compare_dp({3001, 3998, 3333, 3555, 3654, 3521, 3011}, 8750);
    compare_dp({447, 411, 403, 501, 501, 2012}, 1002);
    verify({63, 64, 65, 66, 77, 101, 66, 503}, 137);
    for (int g : {1, 2, 3, 4, 6, 8, 31, 32, 63, 64, 65, 128}) {
        vector<int> a;
        for (int x = 1; x <= 24; ++x) a.push_back(x * g);
        compare_dp(a, 290 * g + 1);
        a.push_back(207 * g + 1);
        a.push_back(263 * g + 3);
        compare_dp(a, 320 * g);
    }
    for (int rep = 0; rep < 72; ++rep) {
        vector<int> a(45 + rng() % 20);
        const int low = 200 + int(rng() % 800);
        int width = 1 + int(rng() % (low / 6));
        for (int& x : a) x = low + int(rng() % width);
        compare_dp(a, low * (3 + int(rng() % 12)) + int(rng() % low));
    }
    verify({126, 127, 129, 131, 134, 139, 177, 281, 9999}, 1025);
    compare_dp({512, 513, 515, 519, 523, 527, 536, 571, 575}, 1955);
    // 少数の大きな値。半分全列挙を含め、答えはスカラー DP と照合。
    for (int rep = 0; rep < 64; ++rep) {
        vector<int> a(12 + rng() % 8);
        for (int& x : a) x = 600 + int(rng() % 7800);
        int sum = std::accumulate(a.begin(), a.end(), 0);
        compare_dp(a, rep & 1 ? sum / 2 : sum * 4 / 5);
    }
    vector<int> big{1000000001, 1000000002, 1000000003, 1000000004,
                    800000003, 800000004, 500000001, 500000002};
    witness(big, 2000000005, true);
    witness(big, 2000000002, false);
    check(subset_sum_max(big, 2000000002) == 1800000008);
    // 半分全列挙の上限 (片側 18 個)。途中の和が int を超える場合も調べる。
    vector<int> boundary(36, 150000001);
    boundary.back() = 150000002;
    witness(boundary, 1950000012, false);
    witness(boundary, 1950000013, true);
    check(subset_sum_max(boundary, 1950000012) == 1800000013);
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
