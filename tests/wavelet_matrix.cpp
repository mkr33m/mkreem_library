#include "../DataStructure/WaveletMatrix.hpp"

#include <algorithm>
#include <climits>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <numeric>
#include <optional>
#include <random>
#include <string>
#include <tuple>
#include <type_traits>
#include <utility>
#include <vector>

#define CHECK(expr) do { \
    if (!(expr)) { \
        std::fprintf(stderr, "line %d: %s\n", __LINE__, #expr); \
        std::abort(); \
    } \
} while (false)

static std::mt19937_64 rng(20261223);
static int pick(int n) { return int(rng() % n); }

template<class Matrix, class T>
void compare_range(const Matrix& wm, const RangeDistinct<T>& distinct,
                   const std::vector<T>& a, int l, int r, const T& x, const T& y) {
    const int n = int(a.size()), m = r - l;
    std::vector<int> order(m);
    std::iota(order.begin(), order.end(), l);
    std::stable_sort(order.begin(), order.end(), [&](int i, int j) { return a[i] < a[j]; });
    if (m) {
        CHECK(wm.min(l, r) == a[order.front()]);
        CHECK(wm.max(l, r) == a[order.back()]);
        CHECK(wm.median(l, r) == a[order[(m - 1) / 2]]);
        const int random_k = pick(m);
        for (int k : {0, random_k, m - 1}) {
            CHECK(wm.kth_smallest(l, r, k) == a[order[k]]);
            CHECK(wm.kth_smallest_index(l, r, k) == order[k]);
        }
        std::stable_sort(order.begin(), order.end(), [&](int i, int j) { return a[i] > a[j]; });
        for (int k : {0, random_k, m - 1}) {
            CHECK(wm.kth_largest(l, r, k) == a[order[k]]);
            CHECK(wm.kth_largest_index(l, r, k) == order[k]);
        }
    }

    std::map<T, int> f;
    std::vector<int> matches;
    std::optional<T> prev, next, floor, higher;
    int smaller = 0, between = 0;
    auto [lo, hi] = std::minmax(x, y);
    for (int i = l; i < r; ++i) {
        const T& v = a[i];
        ++f[v];
        smaller += v < x;
        between += lo <= v && v < hi;
        if (v == x) matches.push_back(i);
        if (v < x && (!prev || *prev < v)) prev = v;
        if (v >= x && (!next || v < *next)) next = v;
        if (v <= x && (!floor || *floor < v)) floor = v;
        if (v > x && (!higher || v < *higher)) higher = v;
    }
    const int equal = int(matches.size());
    CHECK(wm.rank(r, x) == std::count(a.begin(), a.begin() + r, x));
    CHECK(wm.count(l, r, x) == equal);
    CHECK(wm.count_lt(l, r, x) == smaller);
    CHECK(wm.count_le(l, r, x) == smaller + equal);
    CHECK(wm.count_gt(l, r, x) == m - smaller - equal);
    CHECK(wm.count_ge(l, r, x) == m - smaller);
    CHECK(wm.range_freq(l, r, x) == smaller);
    CHECK(wm.range_freq(l, r, lo, hi) == between);
    CHECK(wm.range_freq(l, r, hi, lo) == 0);
    CHECK(wm.prev_value(l, r, x) == prev);
    CHECK(wm.next_value(l, r, x) == next);
    CHECK(wm.floor_value(l, r, x) == floor);
    CHECK(wm.higher_value(l, r, x) == higher);
    if (equal) {
        const int k = pick(equal);
        CHECK(wm.select(l, r, x, k) == matches[k]);
    }
    CHECK(wm.select(l, r, x, equal) == -1);
    CHECK(wm.select(l, r, x, -1) == -1);

    std::vector<std::pair<T, int>> rows(f.begin(), f.end());
    CHECK(distinct.count(l, r) == int(rows.size()));
    CHECK(wm.frequencies(l, r) == rows);
    std::stable_sort(rows.begin(), rows.end(), [](const auto& p, const auto& q) {
        return p.second > q.second;
    });
    const int k = pick(int(rows.size()) + 3);
    rows.resize(std::min(k, int(rows.size())));
    CHECK(wm.top_k(l, r, k) == rows);

    int s = pick(n + 1), t = pick(n + 1);
    if (s > t) std::swap(s, t);
    std::map<T, int> g;
    for (int i = s; i < t; ++i) ++g[a[i]];
    std::vector<std::tuple<T, int, int>> both;
    for (const auto& [v, c] : f) {
        if (g.count(v)) both.emplace_back(v, c, g[v]);
    }
    CHECK(wm.intersect(l, r, s, t) == both);

    if constexpr (std::is_unsigned_v<T> && std::is_same_v<Matrix, WaveletMatrix<T>>) {
        const T mask = T(rng());
        std::vector<T> b;
        for (int i = l; i < r; ++i) b.push_back(a[i] ^ mask);
        std::sort(b.begin(), b.end());
        if (m) {
            const int j = pick(m);
            CHECK(wm.kth_xor(l, r, j, mask) == b[j]);
            CHECK(wm.min_xor(l, r, mask) == b.front());
            CHECK(wm.max_xor(l, r, mask) == b.back());
        }
        for (T bound : {x, T(y ^ mask), m ? b.back() : mask}) {
            auto expected = std::lower_bound(b.begin(), b.end(), bound) - b.begin();
            CHECK(wm.count_xor_lt(l, r, bound, mask) == expected);
        }
    }
}

template<class Matrix, class T>
void compare_batches(const Matrix& wm, const std::vector<T>& a, const std::vector<T>& probes) {
    const int n = int(a.size());
    std::vector<std::tuple<int, int, int>> quantiles;
    std::vector<std::tuple<int, int, T>> counts;
    std::vector<int> smaller, equal;
    std::vector<T> values;
    // 空、一括処理の端数、空区間や範囲外の閾値が混じる場合。
    for (int size : {0, 1, 8, 17, 65, 257}) {
        while (int(counts.size()) < size) {
            int l = pick(n + 1), r = pick(n + 1);
            if (l > r) std::swap(l, r);
            const T& x = l < r && pick(2) ? a[l] : probes[pick(int(probes.size()))];
            counts.emplace_back(l, r, x);
            std::vector<T> sorted(a.begin() + l, a.begin() + r);
            std::sort(sorted.begin(), sorted.end());
            smaller.push_back(int(std::lower_bound(sorted.begin(), sorted.end(), x) - sorted.begin()));
            equal.push_back(int(std::count(sorted.begin(), sorted.end(), x)));
            if (l == r && n) {
                l = pick(n);
                r = l + 1;
                sorted.push_back(a[l]);
            }
            if (l < r) {
                int k = pick(r - l);
                quantiles.emplace_back(l, r, k);
                values.push_back(sorted[k]);
            }
        }
        CHECK(wm.kth_smallest_batch(quantiles) == values);
        CHECK(wm.count_lt_batch(counts) == smaller);
        CHECK(wm.count_batch(counts) == equal);
    }
}

template<class Matrix, class T>
void compare(const std::vector<T>& a, const std::vector<T>& probes) {
    const int n = int(a.size());
    Matrix wm(a);
    const RangeDistinct<T> distinct(a);
    CHECK(wm.size() == n && wm.empty() == a.empty());
    CHECK(distinct.size() == n && distinct.empty() == a.empty());
    if (n == 0 || n == 1 || n >= 5) compare_batches(wm, a, probes);
    std::map<T, int> seen;
    for (int i = 0; i < n; ++i) {
        CHECK(wm.access(i) == a[i] && wm[i] == a[i]);
        CHECK(wm.select(a[i], seen[a[i]]++) == i);
    }
    for (const T& x : probes) {
        CHECK(wm.select(x, seen[x]) == -1);
        CHECK(wm.select(x, -1) == -1);
    }
    auto probe = [&]() -> T {
        if (n && pick(2)) return a[pick(n)];
        return probes[pick(int(probes.size()))];
    };
    for (const T& x : probes) compare_range(wm, distinct, a, 0, n, x, probe());
    if (n <= 8) {
        for (int l = 0; l <= n; ++l) {
            for (int r = l; r <= n; ++r) compare_range(wm, distinct, a, l, r, probe(), probe());
        }
    } else {
        for (int i = 0; i < 60; ++i) {
            int l = pick(n + 1), r = pick(n + 1);
            if (l > r) std::swap(l, r);
            compare_range(wm, distinct, a, l, r, probe(), probe());
        }
    }
    wm.build(std::vector<T>{});
    CHECK(wm.empty() && wm.count(0, 0, probes.front()) == 0);
    wm.build(std::vector<T>(5, probes.back()));
    CHECK(wm.count(1, 5, probes.back()) == 4);
    CHECK(wm.kth_largest_index(2, 5, 1) == 3);
}

static void wide_queries() {
    for (int n : {1, 7, 8, 9, 63, 64, 65, 255, 256, 257, 4097}) {
        std::vector<int> a(n);
        for (int i = 0; i < n; ++i) a[i] = int(rng());
        a[0] = INT_MIN;
        if (n > 1) a[n - 1] = INT_MAX;
        WaveletMatrix<int> direct(a);
        CompressedWaveletMatrix<int> compressed(a);
        std::vector<std::tuple<int, int, int>> qs;
        std::vector<int> expected;
        for (int q : {2047, 2048, 2055}) {
            while (int(qs.size()) < q) {
                int l = pick(n), r = pick(2) ? n : l + 1 + pick(n - l);
                const int k = pick(r - l);
                qs.emplace_back(l, r, k);
                std::vector<int> b(a.begin() + l, a.begin() + r);
                std::nth_element(b.begin(), b.begin() + k, b.end());
                expected.push_back(b[k]);
            }
            CHECK(direct.kth_smallest_batch(qs) == expected);
            CHECK(compressed.kth_smallest_batch(qs) == expected);
        }
    }
}

static void indexed_queries() {
    std::vector<long long> a;
    for (int i = 0; i < 1024; ++i) {
        const int reps = i == 4 ? 64 : i == 5 ? 65 : 1 + i % 3;
        for (int j = 0; j < reps; ++j) a.push_back(i * 10000000001LL);
    }
    a.push_back(LLONG_MIN);
    a.push_back(LLONG_MAX);
    std::shuffle(a.begin(), a.end(), rng);
    CompressedWaveletMatrix wm(a);
    std::vector<long long> keys = a;
    std::sort(keys.begin(), keys.end());
    keys.erase(std::unique(keys.begin(), keys.end()), keys.end());
    std::vector<std::tuple<int, int, long long>> qs;
    std::vector<int> expected;
    const int n = int(a.size());
    for (int i = 0; i < 4097; ++i) {
        int l = pick(n + 1), r = pick(n + 1);
        if (l > r) std::swap(l, r);
        const long long x = i < n ? a[i] : i % 2 ? (4 + i % 4) * 10000000001LL : (long long)(rng() >> 1);
        CHECK(wm.lower_id(x) == std::lower_bound(keys.begin(), keys.end(), x) - keys.begin());
        CHECK(wm.upper_id(x) == std::upper_bound(keys.begin(), keys.end(), x) - keys.begin());
        qs.emplace_back(l, r, x);
        int count = 0;
        for (int j = l; j < r; ++j) {
            if (a[j] == x) CHECK(wm.select(l, r, x, count++) == j);
        }
        CHECK(wm.select(l, r, x, count) == -1 && wm.count(l, r, x) == count);
        expected.push_back(count);
    }
    CHECK(wm.count_batch(qs) == expected);
    const RangeDistinct<long long> distinct(a);
    std::vector<std::pair<int, int>> ranges;
    CHECK(distinct.count_batch(ranges).empty());
    expected.clear();
    std::vector<long long> tmp;
    for (int i = 0; i < 513; ++i) {
        auto [l, r, x] = qs[i];
        ranges.emplace_back(l, r);
        tmp.assign(a.begin() + l, a.begin() + r);
        std::sort(tmp.begin(), tmp.end());
        expected.push_back(int(std::unique(tmp.begin(), tmp.end()) - tmp.begin()));
    }
    CHECK(distinct.count_batch(ranges) == expected);
    wm.build({1, 2, 1});
    CHECK(wm.count(0, 3, 1) == 2 && wm.select(1, 1) == 2);
    wm.build({});
    CHECK(wm.count(0, 0, LLONG_MIN) == 0 && wm.lower_id(5) == 0);
}

static void large_boundaries() {
    // 長い 1 の列と長い 0 の列。word 境界の rank や 16 bit を超える累積値を調べる。
    constexpr int n = 1 << 18;
    std::vector<int> a(n);
    std::fill_n(a.begin(), n / 2, 1);
    const WaveletMatrix<int> wm(a);
    const RangeDistinct<int> distinct(a);
    for (int i = 0; i <= n; ++i) {
        CHECK(wm.rank(i, 1) == std::min(i, n / 2));
        CHECK(wm.rank(i, 0) == std::max(0, i - n / 2));
    }
    CHECK(wm.select(0, n / 2 - 1) == n - 1);
    CHECK(wm.select(1, n / 2 - 1) == n / 2 - 1);
    CHECK(wm.kth_smallest_index(0, n, n / 2 - 1) == n - 1);
    CHECK(distinct.count(0, n) == 2);
    CHECK(distinct.count(n / 2, n) == 1);

    // 圧縮時の基数ソートを符号付き 64 bit の重複列で検査する。
    std::vector<long long> values(4096);
    for (auto& v : values) v = static_cast<long long>(rng() >> 1) - (1LL << 62);
    for (int i = 0; i < 4096; i += 4) values[i] = (i % 8) ? LLONG_MIN : LLONG_MAX;
    const CompressedWaveletMatrix compressed(values);
    for (int i = 0; i < 4096; ++i) CHECK(compressed[i] == values[i]);
    std::sort(values.begin(), values.end());
    for (int i = 0; i < 4096; ++i) CHECK(compressed.kth_smallest(0, 4096, i) == values[i]);
}

int main() {
    wide_queries();
    indexed_queries();
    large_boundaries();
    const std::vector<int> probes{INT_MIN, -2, -1, 0, 1, 2, INT_MAX};
    for (int n = 0, total = 1; n <= 4; ++n, total *= 3) {
        for (int code = 0; code < total; ++code) {
            std::vector<int> a(n);
            int temp = code;
            for (int& v : a) {
                v = temp % 3 - 1;
                temp /= 3;
            }
            compare<WaveletMatrix<int>>(a, probes);
            compare<CompressedWaveletMatrix<int>>(a, probes);
        }
    }
    const std::vector<std::string> words{"", "a", "aa", "abb", "b", "z"};
    compare<CompressedWaveletMatrix<std::string>>({"b", "aa", "", "b", "a", "aa"}, words);
    const std::vector<long long> s{LLONG_MIN, LLONG_MIN + 1, -1, 0, 1, LLONG_MAX - 1, LLONG_MAX};
    compare<WaveletMatrix<long long>>(s, s);
    compare<WaveletMatrix<long long>>({LLONG_MIN, LLONG_MIN + 1, LLONG_MIN + 2}, s);
    compare<WaveletMatrix<long long>>({LLONG_MAX, LLONG_MAX - 1, LLONG_MAX}, s);
    using U = unsigned long long;
    const std::vector<U> u{0, 1, 2, U(1) << 63, ULLONG_MAX - 1, ULLONG_MAX};
    compare<WaveletMatrix<U>>(u, u);
    compare<WaveletMatrix<U>>({ULLONG_MAX, ULLONG_MAX - 2, ULLONG_MAX - 1}, u);
    compare<WaveletMatrix<U>>(std::vector<U>(128, ULLONG_MAX), u);
    for (int n : {1, 7, 31, 32, 33, 63, 64, 65, 127, 128, 129, 255, 256, 257, 511, 512, 513, 1024}) {
        std::vector<int> a(n);
        std::vector<U> b(n);
        for (int i = 0; i < n; ++i) {
            a[i] = pick(3) ? pick(17) - 8 : probes[pick(int(probes.size()))];
            b[i] = n < 130 ? rng() : U(pick(64));
        }
        compare<WaveletMatrix<int>>(a, probes);
        compare<CompressedWaveletMatrix<int>>(a, probes);
        compare<WaveletMatrix<U>>(b, u);
    }
}
