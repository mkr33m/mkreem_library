#include "../DataStructure/TopkSumStructure.hpp"

#include <algorithm>
#include <climits>
#include <cstdio>
#include <cstdlib>
#include <random>
#include <vector>

#define CHECK(expr) do { \
    if (!(expr)) { \
        std::fprintf(stderr, "line %d: %s\n", __LINE__, #expr); \
        std::abort(); \
    } \
} while (false)

static void boundary_cases() {
    CompressedTopkSum<int> empty({});
    CHECK(empty.empty() && !empty.contains(0) && !empty.try_erase(1));
    CHECK(empty.sum_smallest(0) == 0 && empty.sum_largest(INT_MAX) == 0);
    CHECK(empty.sum_range(0, 0) == 0 && empty.sum_all() == 0);
    empty.insert(42, 0);
    CHECK(empty.try_erase(42, 0));
    empty.clear();

    CompressedTopkSum<int, long long> bulk({-2, 5, 5, 0});
    bulk.insert(5, INT_MAX - 1);
    bulk.insert(-2);
    CHECK(bulk.size() == INT_MAX && bulk.count(5) == INT_MAX - 1);
    CHECK(bulk.kth_largest(INT_MAX - 1) == -2 && bulk.kth_smallest(1) == 5);
    CHECK(bulk.sum_largest(INT_MAX - 1) == 5LL * (INT_MAX - 1));
    CHECK(bulk.sum_smallest(INT_MAX) == 5LL * (INT_MAX - 1) - 2);
    CHECK(bulk.sum_range(1, INT_MAX - 1) == 5LL * (INT_MAX - 2));
    CHECK(!bulk.try_erase(5, INT_MAX) && bulk.size() == INT_MAX);
    bulk.erase(5, INT_MAX - 1);
    CHECK(!bulk.contains(5) && bulk.sum_all() == -2);
    bulk.clear();
    bulk.insert(0);
    CHECK(bulk.size() == 1 && bulk.kth_largest(0) == 0);

    // Fenwick 木の部分和や差の途中だけが符号付きの範囲を超える。
    CompressedTopkSum<long long> extremes({LLONG_MAX, LLONG_MIN, -1, 1});
    extremes.insert(LLONG_MIN);
    extremes.insert(LLONG_MAX);
    extremes.insert(-1);
    extremes.insert(1);
    CHECK(extremes.sum_smallest(1) == LLONG_MIN);
    CHECK(extremes.sum_range(1, 3) == 0);
    CHECK(extremes.sum_largest(1) == LLONG_MAX);
    CHECK(extremes.sum_all() == -1);
    extremes.erase(LLONG_MIN);
    CHECK(extremes.sum_all() == LLONG_MAX);
    extremes.erase(LLONG_MAX);
    CHECK(extremes.sum_all() == 0);

#ifdef __SIZEOF_INT128__
    CompressedTopkSum<long long, __int128> wide({LLONG_MIN, LLONG_MAX});
    wide.insert(LLONG_MIN, 2);
    wide.insert(LLONG_MAX, 3);
    CHECK(wide.sum_smallest(2) == __int128(LLONG_MIN) * 2);
    CHECK(wide.sum_largest(3) == __int128(LLONG_MAX) * 3);
    CHECK(wide.sum_range(1, 4) == __int128(LLONG_MAX) - 1);
#endif
}

static void random_cases() {
    std::mt19937 rng(914513);
    for (int m : {1, 2, 3, 4, 5, 7, 8, 9, 15, 16, 17, 63, 64, 65, 257}) {
        std::vector<int> keys;
        for (int i = 0; i < m; ++i) {
            keys.push_back((2 * i - m) * 7000000);
            if (i % 3 == 0) keys.push_back(keys.back());
        }
        std::shuffle(keys.begin(), keys.end(), rng);
        CompressedTopkSum<int, long long> ds(keys);
        std::vector<int> sorted;
        for (int iter = 0; iter < 1200; ++iter) {
            const int x = keys[rng() % keys.size()];
            const int copies = static_cast<int>(rng() % 6);
            const int old = static_cast<int>(std::count(sorted.begin(), sorted.end(), x));
            if (rng() % 23 == 0) {
                ds.clear();
                sorted.clear();
            } else if (rng() % 2 == 0) {
                ds.insert(x, copies);
                sorted.insert(std::upper_bound(sorted.begin(), sorted.end(), x), copies, x);
            } else if (!sorted.empty() && rng() % 2 == 0) {
                const auto it = sorted.begin() + rng() % sorted.size();
                ds.erase(*it);
                sorted.erase(it);
            } else {
                CHECK(ds.try_erase(x, copies) == (old >= copies));
                if (old >= copies) {
                    const auto it = std::lower_bound(sorted.begin(), sorted.end(), x);
                    sorted.erase(it, it + copies);
                }
            }

            const int n = static_cast<int>(sorted.size());
            CHECK(ds.size() == n && ds.empty() == sorted.empty());
            CHECK(ds.count(x) == std::count(sorted.begin(), sorted.end(), x));
            CHECK(ds.contains(x) == std::binary_search(sorted.begin(), sorted.end(), x));
            CHECK(!ds.contains(x + 1) && !ds.try_erase(x + 1));
            std::vector<long long> pref(n + 1);
            for (int i = 0; i < n; ++i) {
                pref[i + 1] = pref[i] + sorted[i];
                CHECK(ds.kth_smallest(i) == sorted[i]);
                CHECK(ds.kth_largest(i) == sorted[n - 1 - i]);
            }
            CHECK(ds.sum_all() == pref[n]);
            for (int k = 0; k <= n + 1; ++k) {
                CHECK(ds.sum_smallest(k) == pref[std::min(k, n)]);
                CHECK(ds.sum_largest(k) == pref[n] - pref[std::max(0, n - k)]);
                const int r = std::min(k, n);
                const int l = static_cast<int>(rng() % (r + 1));
                CHECK(ds.sum_range(l, r) == pref[r] - pref[l]);
            }
        }
    }
}

int main() {
    boundary_cases();
    random_cases();
}
